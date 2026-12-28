#include "HardwareInfo/WmiClient.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <wbemidl.h>
#include <comdef.h>
#include "i18n/I18n.h"
#endif

namespace lc {

#ifdef Q_OS_WIN
namespace {

QString variantToString(const VARIANT &value)
{
    if (value.vt == VT_NULL || value.vt == VT_EMPTY) {
        return {};
    }

    VARIANT converted;
    VariantInit(&converted);
    QString result;
    if (SUCCEEDED(VariantChangeType(&converted, const_cast<VARIANT *>(&value), 0, VT_BSTR))
        && converted.bstrVal != nullptr) {
        result = QString::fromWCharArray(converted.bstrVal).trimmed();
    }
    VariantClear(&converted);
    return result;
}

QVariant variantToQVariant(const VARIANT &value)
{
    if ((value.vt & VT_ARRAY) && value.parray != nullptr) {
        SAFEARRAY *array = value.parray;
        VARTYPE elementType = value.vt & VT_TYPEMASK;
        LONG lower = 0;
        LONG upper = -1;
        SafeArrayGetLBound(array, 1, &lower);
        SafeArrayGetUBound(array, 1, &upper);
        const int count = (upper >= lower) ? static_cast<int>(upper - lower + 1) : 0;
        if (elementType == VT_UI1) {
            void *data = nullptr;
            if (SUCCEEDED(SafeArrayAccessData(array, &data)) && data != nullptr) {
                QByteArray bytes(static_cast<const char *>(data), count);
                SafeArrayUnaccessData(array);
                return bytes;
            }
        }
        QVariantList list;
        for (LONG i = lower; i <= upper; ++i) {
            VARIANT item;
            VariantInit(&item);
            if (SUCCEEDED(SafeArrayGetElement(array, &i, &item))) {
                list << variantToQVariant(item);
                VariantClear(&item);
            }
        }
        return list;
    }

    switch (value.vt) {
    case VT_I2:
        return static_cast<int>(value.iVal);
    case VT_I4:
        return static_cast<int>(value.lVal);
    case VT_UI2:
        return static_cast<uint>(value.uiVal);
    case VT_UI4:
        return static_cast<qulonglong>(value.ulVal);
    case VT_I8:
        return static_cast<qlonglong>(value.llVal);
    case VT_UI8:
        return static_cast<qulonglong>(value.ullVal);
    case VT_BOOL:
        return value.boolVal == VARIANT_TRUE;
    case VT_R4:
        return static_cast<double>(value.fltVal);
    case VT_R8:
        return value.dblVal;
    case VT_BSTR:
        return value.bstrVal ? QString::fromWCharArray(value.bstrVal).trimmed() : QString();
    default:
        return variantToString(value);
    }
}

} // namespace
#endif

WmiClient::WmiClient()
{
    initialize();
}

WmiClient::~WmiClient()
{
    shutdown();
}

bool WmiClient::initialize()
{
#ifdef Q_OS_WIN
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (hr == S_OK) {
        m_comInitialized = true;
    } else if (hr == S_FALSE || hr == RPC_E_CHANGED_MODE) {
        m_comInitialized = false;
    } else {
        m_lastError = I18n::t("Failed to initialise COM for WMI.");
        return false;
    }

    hr = CoInitializeSecurity(nullptr,
                              -1,
                              nullptr,
                              nullptr,
                              RPC_C_AUTHN_LEVEL_DEFAULT,
                              RPC_C_IMP_LEVEL_IMPERSONATE,
                              nullptr,
                              EOAC_NONE,
                              nullptr);
    if (FAILED(hr) && hr != RPC_E_TOO_LATE) {
        m_lastError = I18n::t("Failed to configure COM security.");
        return false;
    }

    IWbemLocator *locator = nullptr;
    hr = CoCreateInstance(CLSID_WbemLocator,
                          nullptr,
                          CLSCTX_INPROC_SERVER,
                          IID_IWbemLocator,
                          reinterpret_cast<void **>(&locator));
    if (FAILED(hr) || locator == nullptr) {
        m_lastError = I18n::t("The WMI service is unavailable.");
        return false;
    }

    m_locator = locator;
    m_ready = true;
    return true;
#else
    m_lastError = I18n::t("WMI is only available on Windows.");
    return false;
#endif
}

void WmiClient::shutdown()
{
#ifdef Q_OS_WIN
    if (m_locator != nullptr) {
        static_cast<IWbemLocator *>(m_locator)->Release();
        m_locator = nullptr;
    }
    if (m_comInitialized) {
        CoUninitialize();
        m_comInitialized = false;
    }
#endif
    m_ready = false;
}

QVector<QMap<QString, QVariant>> WmiClient::query(const QString &wql, const QString &nameSpace)
{
    QVector<QMap<QString, QVariant>> rows;
#ifdef Q_OS_WIN
    if (!m_ready || m_locator == nullptr) {
        return rows;
    }

    IWbemServices *services = nullptr;
    HRESULT hr = static_cast<IWbemLocator *>(m_locator)->ConnectServer(
        _bstr_t(nameSpace.toStdWString().c_str()),
        nullptr,
        nullptr,
        nullptr,
        0,
        nullptr,
        nullptr,
        &services);
    if (FAILED(hr) || services == nullptr) {
        m_lastError = I18n::t("Failed to connect to the WMI namespace %1.").arg(nameSpace);
        return rows;
    }

    hr = CoSetProxyBlanket(services,
                           RPC_C_AUTHN_WINNT,
                           RPC_C_AUTHZ_NONE,
                           nullptr,
                           RPC_C_AUTHN_LEVEL_CALL,
                           RPC_C_IMP_LEVEL_IMPERSONATE,
                           nullptr,
                           EOAC_NONE);
    if (FAILED(hr)) {
        services->Release();
        m_lastError = I18n::t("Failed to configure the WMI proxy.");
        return rows;
    }

    IEnumWbemClassObject *enumerator = nullptr;
    hr = services->ExecQuery(_bstr_t(L"WQL"),
                             _bstr_t(wql.toStdWString().c_str()),
                             WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                             nullptr,
                             &enumerator);
    if (FAILED(hr) || enumerator == nullptr) {
        services->Release();
        m_lastError = I18n::t("WMI query failed: %1").arg(wql);
        return rows;
    }

    while (true) {
        IWbemClassObject *object = nullptr;
        ULONG returned = 0;
        hr = enumerator->Next(5000, 1, &object, &returned);
        if (FAILED(hr) || returned == 0 || object == nullptr) {
            break;
        }

        QMap<QString, QVariant> row;
        hr = object->BeginEnumeration(WBEM_FLAG_NONSYSTEM_ONLY);
        if (SUCCEEDED(hr)) {
            while (true) {
                BSTR name = nullptr;
                VARIANT value;
                VariantInit(&value);
                CIMTYPE type = 0;
                hr = object->Next(0, &name, &value, &type, nullptr);
                if (hr != WBEM_S_NO_ERROR) {
                    VariantClear(&value);
                    break;
                }
                if (name != nullptr) {
                    row.insert(QString::fromWCharArray(name), variantToQVariant(value));
                    SysFreeString(name);
                }
                VariantClear(&value);
            }
            object->EndEnumeration();
        }

        rows.push_back(row);
        object->Release();
    }

    enumerator->Release();
    services->Release();
#else
    Q_UNUSED(wql);
    Q_UNUSED(nameSpace);
#endif
    return rows;
}

} // namespace lc
