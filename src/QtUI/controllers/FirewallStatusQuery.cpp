#include "QtUI/controllers/FirewallStatusQuery.h"

#include <windows.h>
#include <comdef.h>
#include <netfw.h>

namespace netmon::ui {

FirewallStatus QueryFirewallStatus() {
    FirewallStatus status;

    // The Qt event loop already initialized COM on this thread in most
    // cases; RPC_E_CHANGED_MODE just means it's usable with another model.
    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool needUninit = SUCCEEDED(initHr);

    {
        INetFwPolicy2* policy = nullptr;
        HRESULT hr = CoCreateInstance(__uuidof(NetFwPolicy2), nullptr, CLSCTX_INPROC_SERVER,
                                      __uuidof(INetFwPolicy2),
                                      reinterpret_cast<void**>(&policy));
        if (SUCCEEDED(hr) && policy != nullptr) {
            VARIANT_BOOL enabled = VARIANT_FALSE;
            if (SUCCEEDED(policy->get_FirewallEnabled(NET_FW_PROFILE2_DOMAIN, &enabled)))
                status.domainEnabled = enabled == VARIANT_TRUE;
            if (SUCCEEDED(policy->get_FirewallEnabled(NET_FW_PROFILE2_PRIVATE, &enabled)))
                status.privateEnabled = enabled == VARIANT_TRUE;
            if (SUCCEEDED(policy->get_FirewallEnabled(NET_FW_PROFILE2_PUBLIC, &enabled)))
                status.publicEnabled = enabled == VARIANT_TRUE;

            INetFwRules* rules = nullptr;
            if (SUCCEEDED(policy->get_Rules(&rules)) && rules != nullptr) {
                long count = 0;
                if (SUCCEEDED(rules->get_Count(&count))) {
                    status.ruleCount = static_cast<int>(count);
                }

                // Count enabled rules (single pass over the collection).
                IUnknown* enumUnknown = nullptr;
                if (SUCCEEDED(rules->get__NewEnum(&enumUnknown)) && enumUnknown != nullptr) {
                    IEnumVARIANT* enumerator = nullptr;
                    if (SUCCEEDED(enumUnknown->QueryInterface(IID_IEnumVARIANT,
                                      reinterpret_cast<void**>(&enumerator)))) {
                        VARIANT item;
                        VariantInit(&item);
                        while (enumerator->Next(1, &item, nullptr) == S_OK) {
                            if (item.vt == VT_DISPATCH && item.pdispVal != nullptr) {
                                INetFwRule* rule = nullptr;
                                if (SUCCEEDED(item.pdispVal->QueryInterface(
                                        __uuidof(INetFwRule),
                                        reinterpret_cast<void**>(&rule)))) {
                                    VARIANT_BOOL ruleEnabled = VARIANT_FALSE;
                                    if (SUCCEEDED(rule->get_Enabled(&ruleEnabled)) &&
                                        ruleEnabled == VARIANT_TRUE) {
                                        ++status.enabledRuleCount;
                                    }
                                    rule->Release();
                                }
                            }
                            VariantClear(&item);
                        }
                        enumerator->Release();
                    }
                    enumUnknown->Release();
                }
                rules->Release();
            }

            status.queried = true;
            policy->Release();
        }
    }

    if (needUninit) {
        CoUninitialize();
    }
    return status;
}

} // namespace netmon::ui
