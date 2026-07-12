#pragma once

#include "Infrastructure/PackagedTestRuntime.h"

#include <UIAutomationClient.h>
#include <wil/com.h>
#include <winrt/base.h>

#include <cmath>
#include <string>

namespace Stereo2Spatial::Tests
{
inline wil::com_ptr_nothrow<IUIAutomation> CreateUiAutomation()
{
    wil::com_ptr_nothrow<IUIAutomation> automation;
    auto result = ::CoCreateInstance(
        CLSID_CUIAutomation8,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(automation.put()));
    if (FAILED(result))
    {
        winrt::check_hresult(::CoCreateInstance(
            CLSID_CUIAutomation,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(automation.put())));
    }

    return automation;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindDescendantByStringProperty(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    PROPERTYID propertyId,
    std::wstring_view value)
{
    if (automation == nullptr || root == nullptr)
    {
        return nullptr;
    }

    VARIANT variant{};
    ::VariantInit(&variant);
    variant.vt = VT_BSTR;
    variant.bstrVal = ::SysAllocStringLen(value.data(), static_cast<UINT>(value.size()));
    if (variant.bstrVal == nullptr)
    {
        return nullptr;
    }

    wil::com_ptr_nothrow<IUIAutomationCondition> condition;
    auto const conditionResult = automation->CreatePropertyCondition(
        propertyId,
        variant,
        condition.put());
    ::VariantClear(&variant);
    winrt::check_hresult(conditionResult);

    wil::com_ptr_nothrow<IUIAutomationElement> element;
    auto const findResult = root->FindFirst(TreeScope_Subtree, condition.get(), element.put());
    if (FAILED(findResult))
    {
        return nullptr;
    }

    return element;
}

inline bool IsAutomationElementVisible(IUIAutomationElement* element)
{
    if (element == nullptr)
    {
        return false;
    }

    BOOL isOffscreen = TRUE;
    if (FAILED(element->get_CurrentIsOffscreen(&isOffscreen)))
    {
        return true;
    }

    return isOffscreen == FALSE;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindVisibleDescendantByStringProperty(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    PROPERTYID propertyId,
    std::wstring_view value)
{
    if (automation == nullptr || root == nullptr)
    {
        return nullptr;
    }

    VARIANT variant{};
    ::VariantInit(&variant);
    variant.vt = VT_BSTR;
    variant.bstrVal = ::SysAllocStringLen(value.data(), static_cast<UINT>(value.size()));
    if (variant.bstrVal == nullptr)
    {
        return nullptr;
    }

    wil::com_ptr_nothrow<IUIAutomationCondition> condition;
    auto const conditionResult = automation->CreatePropertyCondition(
        propertyId,
        variant,
        condition.put());
    ::VariantClear(&variant);
    winrt::check_hresult(conditionResult);

    wil::com_ptr_nothrow<IUIAutomationElementArray> elements;
    auto const findResult = root->FindAll(TreeScope_Subtree, condition.get(), elements.put());
    if (FAILED(findResult) || !elements)
    {
        return nullptr;
    }

    int length = 0;
    winrt::check_hresult(elements->get_Length(&length));
    for (int index = 0; index < length; ++index)
    {
        wil::com_ptr_nothrow<IUIAutomationElement> candidate;
        if (FAILED(elements->GetElement(index, candidate.put())) || !candidate)
        {
            continue;
        }

        if (IsAutomationElementVisible(candidate.get()))
        {
            return candidate;
        }
    }

    return nullptr;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindDescendantByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId)
{
    return FindDescendantByStringProperty(
        automation,
        root,
        UIA_AutomationIdPropertyId,
        automationId);
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindVisibleDescendantByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId)
{
    return FindVisibleDescendantByStringProperty(
        automation,
        root,
        UIA_AutomationIdPropertyId,
        automationId);
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindDescendantByName(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name)
{
    return FindDescendantByStringProperty(
        automation,
        root,
        UIA_NamePropertyId,
        name);
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindDescendantByNameAndControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name,
    CONTROLTYPEID controlTypeId)
{
    if (automation == nullptr || root == nullptr)
    {
        return nullptr;
    }

    VARIANT nameVariant{};
    ::VariantInit(&nameVariant);
    nameVariant.vt = VT_BSTR;
    nameVariant.bstrVal = ::SysAllocStringLen(name.data(), static_cast<UINT>(name.size()));
    if (nameVariant.bstrVal == nullptr)
    {
        return nullptr;
    }

    VARIANT controlTypeVariant{};
    ::VariantInit(&controlTypeVariant);
    controlTypeVariant.vt = VT_I4;
    controlTypeVariant.lVal = controlTypeId;

    wil::com_ptr_nothrow<IUIAutomationCondition> nameCondition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_NamePropertyId,
        nameVariant,
        nameCondition.put()));
    ::VariantClear(&nameVariant);

    wil::com_ptr_nothrow<IUIAutomationCondition> controlTypeCondition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_ControlTypePropertyId,
        controlTypeVariant,
        controlTypeCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationCondition> combinedCondition;
    winrt::check_hresult(automation->CreateAndCondition(
        nameCondition.get(),
        controlTypeCondition.get(),
        combinedCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationElement> element;
    auto const findResult = root->FindFirst(TreeScope_Subtree, combinedCondition.get(), element.put());
    if (FAILED(findResult))
    {
        return nullptr;
    }

    return element;
}

inline wil::com_ptr_nothrow<IUIAutomationElement>
FindVisibleDescendantByNameAndControlTypeForProcess(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name,
    CONTROLTYPEID controlTypeId,
    int processId)
{
    if (automation == nullptr || root == nullptr || processId <= 0)
    {
        return nullptr;
    }

    VARIANT nameVariant{};
    ::VariantInit(&nameVariant);
    nameVariant.vt = VT_BSTR;
    nameVariant.bstrVal = ::SysAllocStringLen(name.data(), static_cast<UINT>(name.size()));
    if (nameVariant.bstrVal == nullptr)
    {
        return nullptr;
    }

    VARIANT controlTypeVariant{};
    ::VariantInit(&controlTypeVariant);
    controlTypeVariant.vt = VT_I4;
    controlTypeVariant.lVal = controlTypeId;

    VARIANT processIdVariant{};
    ::VariantInit(&processIdVariant);
    processIdVariant.vt = VT_I4;
    processIdVariant.lVal = processId;

    wil::com_ptr_nothrow<IUIAutomationCondition> nameCondition;
    auto const nameConditionResult = automation->CreatePropertyCondition(
        UIA_NamePropertyId,
        nameVariant,
        nameCondition.put());
    ::VariantClear(&nameVariant);
    winrt::check_hresult(nameConditionResult);

    wil::com_ptr_nothrow<IUIAutomationCondition> controlTypeCondition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_ControlTypePropertyId,
        controlTypeVariant,
        controlTypeCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationCondition> processIdCondition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_ProcessIdPropertyId,
        processIdVariant,
        processIdCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationCondition> namedListItemCondition;
    winrt::check_hresult(automation->CreateAndCondition(
        nameCondition.get(),
        controlTypeCondition.get(),
        namedListItemCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationCondition> combinedCondition;
    winrt::check_hresult(automation->CreateAndCondition(
        namedListItemCondition.get(),
        processIdCondition.get(),
        combinedCondition.put()));

    wil::com_ptr_nothrow<IUIAutomationElementArray> elements;
    auto const findResult = root->FindAll(
        TreeScope_Subtree,
        combinedCondition.get(),
        elements.put());
    if (FAILED(findResult) || !elements)
    {
        return nullptr;
    }

    int length = 0;
    winrt::check_hresult(elements->get_Length(&length));
    for (int index = 0; index < length; ++index)
    {
        wil::com_ptr_nothrow<IUIAutomationElement> candidate;
        if (FAILED(elements->GetElement(index, candidate.put())) || !candidate)
        {
            continue;
        }

        if (IsAutomationElementVisible(candidate.get()))
        {
            return candidate;
        }
    }

    return nullptr;
}

inline wil::com_ptr_nothrow<IUIAutomationElement>
WaitForVisibleDescendantByNameAndControlTypeForProcess(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name,
    CONTROLTYPEID controlTypeId,
    int processId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, name, controlTypeId, processId]()
        {
            return FindVisibleDescendantByNameAndControlTypeForProcess(
                automation,
                root,
                name,
                controlTypeId,
                processId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForDescendantByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, automationId]()
        {
            return FindDescendantByAutomationId(automation, root, automationId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForVisibleDescendantByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, automationId]()
        {
            return FindVisibleDescendantByAutomationId(automation, root, automationId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForDescendantByName(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, name]()
        {
            return FindDescendantByName(automation, root, name);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForDescendantByNameAndControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view name,
    CONTROLTYPEID controlTypeId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, name, controlTypeId]()
        {
            return FindDescendantByNameAndControlType(automation, root, name, controlTypeId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindDescendantByControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    CONTROLTYPEID controlTypeId)
{
    if (automation == nullptr || root == nullptr)
    {
        return nullptr;
    }

    VARIANT controlTypeVariant{};
    ::VariantInit(&controlTypeVariant);
    controlTypeVariant.vt = VT_I4;
    controlTypeVariant.lVal = controlTypeId;

    wil::com_ptr_nothrow<IUIAutomationCondition> condition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_ControlTypePropertyId,
        controlTypeVariant,
        condition.put()));

    wil::com_ptr_nothrow<IUIAutomationElement> element;
    auto const findResult = root->FindFirst(TreeScope_Subtree, condition.get(), element.put());
    if (FAILED(findResult))
    {
        return nullptr;
    }

    return element;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindVisibleDescendantByControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    CONTROLTYPEID controlTypeId)
{
    if (automation == nullptr || root == nullptr)
    {
        return nullptr;
    }

    VARIANT controlTypeVariant{};
    ::VariantInit(&controlTypeVariant);
    controlTypeVariant.vt = VT_I4;
    controlTypeVariant.lVal = controlTypeId;

    wil::com_ptr_nothrow<IUIAutomationCondition> condition;
    winrt::check_hresult(automation->CreatePropertyCondition(
        UIA_ControlTypePropertyId,
        controlTypeVariant,
        condition.put()));

    wil::com_ptr_nothrow<IUIAutomationElementArray> elements;
    auto const findResult = root->FindAll(TreeScope_Subtree, condition.get(), elements.put());
    if (FAILED(findResult) || !elements)
    {
        return nullptr;
    }

    int length = 0;
    winrt::check_hresult(elements->get_Length(&length));
    for (int index = 0; index < length; ++index)
    {
        wil::com_ptr_nothrow<IUIAutomationElement> candidate;
        if (FAILED(elements->GetElement(index, candidate.put())) || !candidate)
        {
            continue;
        }

        if (IsAutomationElementVisible(candidate.get()))
        {
            return candidate;
        }
    }

    return nullptr;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForDescendantByControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    CONTROLTYPEID controlTypeId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, controlTypeId]()
        {
            return FindDescendantByControlType(automation, root, controlTypeId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForVisibleDescendantByControlType(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    CONTROLTYPEID controlTypeId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, controlTypeId]()
        {
            return FindVisibleDescendantByControlType(automation, root, controlTypeId);
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline bool IsElementEnabled(IUIAutomationElement* element)
{
    BOOL enabled = FALSE;
    winrt::check_hresult(element->get_CurrentIsEnabled(&enabled));
    return enabled == TRUE;
}

inline RECT ElementBoundingRectangle(IUIAutomationElement* element)
{
    RECT rectangle{};
    winrt::check_hresult(element->get_CurrentBoundingRectangle(&rectangle));
    return rectangle;
}

inline std::wstring ReadElementName(IUIAutomationElement* element)
{
    BSTR name = nullptr;
    winrt::check_hresult(element->get_CurrentName(&name));
    auto const freeName = wil::scope_exit([&]() noexcept
                                          { ::SysFreeString(name); });
    return name != nullptr ? std::wstring(name, ::SysStringLen(name)) : std::wstring{};
}

inline int ReadElementProcessId(IUIAutomationElement* element)
{
    if (element == nullptr)
    {
        return 0;
    }

    int processId = 0;
    winrt::check_hresult(element->get_CurrentProcessId(&processId));
    return processId;
}

inline std::wstring ReadSingleSelectedElementName(IUIAutomationElement* element)
{
    if (element == nullptr)
    {
        return {};
    }

    wil::com_ptr_nothrow<IUIAutomationSelectionPattern> selection;
    if (FAILED(element->GetCurrentPatternAs(
            UIA_SelectionPatternId,
            IID_PPV_ARGS(selection.put()))) ||
        !selection)
    {
        return {};
    }

    wil::com_ptr_nothrow<IUIAutomationElementArray> selectedElements;
    if (FAILED(selection->GetCurrentSelection(selectedElements.put())) ||
        !selectedElements)
    {
        return {};
    }

    int length = 0;
    if (FAILED(selectedElements->get_Length(&length)) || length != 1)
    {
        return {};
    }

    wil::com_ptr_nothrow<IUIAutomationElement> selectedElement;
    if (FAILED(selectedElements->GetElement(0, selectedElement.put())) ||
        !selectedElement)
    {
        return {};
    }

    return ReadElementName(selectedElement.get());
}

inline std::wstring WaitForSingleSelectedElementName(
    IUIAutomationElement* element,
    std::wstring_view expectedName,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<std::wstring>(
        {},
        timeout,
        [element]()
        {
            return ReadSingleSelectedElementName(element);
        },
        [expectedName](std::wstring const& selectedName)
        {
            return selectedName == expectedName;
        });
}

inline void ActivateElement(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationSelectionItemPattern> selectionItem;
    if (SUCCEEDED(element->GetCurrentPatternAs(
            UIA_SelectionItemPatternId,
            IID_PPV_ARGS(selectionItem.put()))) &&
        selectionItem)
    {
        winrt::check_hresult(selectionItem->Select());
        return;
    }

    wil::com_ptr_nothrow<IUIAutomationInvokePattern> invoke;
    winrt::check_hresult(element->GetCurrentPatternAs(
        UIA_InvokePatternId,
        IID_PPV_ARGS(invoke.put())));
    winrt::check_hresult(invoke->Invoke());
}

inline void ExpandElement(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationExpandCollapsePattern> expandCollapse;
    winrt::check_hresult(element->GetCurrentPatternAs(
        UIA_ExpandCollapsePatternId,
        IID_PPV_ARGS(expandCollapse.put())));
    winrt::check_hresult(expandCollapse->Expand());
}

inline void CollapseElement(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationExpandCollapsePattern> expandCollapse;
    winrt::check_hresult(element->GetCurrentPatternAs(
        UIA_ExpandCollapsePatternId,
        IID_PPV_ARGS(expandCollapse.put())));
    winrt::check_hresult(expandCollapse->Collapse());
}

inline ToggleState ReadToggleState(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationTogglePattern> toggle;
    winrt::check_hresult(element->GetCurrentPatternAs(
        UIA_TogglePatternId,
        IID_PPV_ARGS(toggle.put())));

    ToggleState state = ToggleState_Off;
    winrt::check_hresult(toggle->get_CurrentToggleState(&state));
    return state;
}

inline void ToggleElement(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationTogglePattern> toggle;
    winrt::check_hresult(element->GetCurrentPatternAs(
        UIA_TogglePatternId,
        IID_PPV_ARGS(toggle.put())));
    winrt::check_hresult(toggle->Toggle());
}

inline wil::com_ptr_nothrow<IUIAutomationValuePattern> TryGetValuePattern(IUIAutomationElement* element)
{
    if (element == nullptr)
    {
        return nullptr;
    }

    wil::com_ptr_nothrow<IUIAutomationValuePattern> valuePattern;
    if (FAILED(element->GetCurrentPatternAs(
            UIA_ValuePatternId,
            IID_PPV_ARGS(valuePattern.put()))))
    {
        return nullptr;
    }

    return valuePattern;
}

inline void SetTextElementValue(
    IUIAutomation* automation,
    IUIAutomationElement* element,
    std::wstring_view value)
{
    auto setValue =
        [value](IUIAutomationValuePattern* valuePattern)
    {
        auto text = ::SysAllocStringLen(
            value.data(),
            static_cast<UINT>(value.size()));
        Assert::IsNotNull(text, L"Failed to allocate a BSTR for the automation text update.");
        auto const freeText = wil::scope_exit([&]() noexcept
                                              { ::SysFreeString(text); });
        winrt::check_hresult(valuePattern->SetValue(text));
    };

    if (auto const valuePattern = TryGetValuePattern(element))
    {
        setValue(valuePattern.get());
        return;
    }

    auto const editElement = FindVisibleDescendantByControlType(
        automation,
        element,
        UIA_EditControlTypeId);
    Assert::IsNotNull(editElement.get(), L"Element did not expose an editable text target.");

    auto const valuePattern = TryGetValuePattern(editElement.get());
    Assert::IsNotNull(valuePattern.get(), L"Editable text target did not expose ValuePattern.");
    setValue(valuePattern.get());
}

inline bool IsSelectionItemSelected(IUIAutomationElement* element)
{
    wil::com_ptr_nothrow<IUIAutomationSelectionItemPattern> selectionItem;
    if (element == nullptr ||
        FAILED(element->GetCurrentPatternAs(
            UIA_SelectionItemPatternId,
            IID_PPV_ARGS(selectionItem.put()))) ||
        !selectionItem)
    {
        return false;
    }

    BOOL selected = FALSE;
    winrt::check_hresult(selectionItem->get_CurrentIsSelected(&selected));
    return selected != FALSE;
}

inline wil::com_ptr_nothrow<IUIAutomationElement> FindAncestorByControlType(
    IUIAutomation* automation,
    IUIAutomationElement* element,
    CONTROLTYPEID controlTypeId)
{
    if (automation == nullptr || element == nullptr)
    {
        return nullptr;
    }

    wil::com_ptr_nothrow<IUIAutomationTreeWalker> walker;
    winrt::check_hresult(automation->get_ControlViewWalker(walker.put()));

    wil::com_ptr_nothrow<IUIAutomationElement> current(element);
    for (uint32_t depth = 0; current && depth < 64; ++depth)
    {
        CONTROLTYPEID currentType = 0;
        if (SUCCEEDED(current->get_CurrentControlType(&currentType)) &&
            currentType == controlTypeId)
        {
            return current;
        }

        wil::com_ptr_nothrow<IUIAutomationElement> parent;
        if (FAILED(walker->GetParentElement(current.get(), parent.put())) || !parent)
        {
            break;
        }
        current = std::move(parent);
    }
    return nullptr;
}

inline wil::com_ptr_nothrow<IUIAutomationRangeValuePattern> TryGetRangeValuePattern(IUIAutomationElement* element)
{
    if (element == nullptr)
    {
        return nullptr;
    }

    wil::com_ptr_nothrow<IUIAutomationRangeValuePattern> rangeValuePattern;
    if (FAILED(element->GetCurrentPatternAs(
            UIA_RangeValuePatternId,
            IID_PPV_ARGS(rangeValuePattern.put()))))
    {
        return nullptr;
    }

    return rangeValuePattern;
}

inline void SetNumericElementValue(
    IUIAutomation* automation,
    IUIAutomationElement* element,
    double value)
{
    auto const setTextValue =
        [value](IUIAutomationValuePattern* valuePattern)
    {
        auto const textValue = std::to_wstring(value);
        auto text = ::SysAllocStringLen(textValue.data(), static_cast<UINT>(textValue.size()));
        Assert::IsNotNull(text, L"Failed to allocate a BSTR for the automation value update.");
        auto const freeText = wil::scope_exit([&]() noexcept
                                              { ::SysFreeString(text); });
        winrt::check_hresult(valuePattern->SetValue(text));
    };

    if (auto const rangeValuePattern = TryGetRangeValuePattern(element))
    {
        winrt::check_hresult(rangeValuePattern->SetValue(value));
        return;
    }

    if (auto const valuePattern = TryGetValuePattern(element))
    {
        setTextValue(valuePattern.get());
        return;
    }

    auto const spinnerElement = FindVisibleDescendantByControlType(
        automation,
        element,
        UIA_SpinnerControlTypeId);
    if (auto const rangeValuePattern = TryGetRangeValuePattern(spinnerElement.get()))
    {
        winrt::check_hresult(rangeValuePattern->SetValue(value));
        return;
    }

    auto const editElement = FindVisibleDescendantByControlType(
        automation,
        element,
        UIA_EditControlTypeId);
    Assert::IsNotNull(editElement.get(), L"Element did not expose an editable value target.");

    if (auto const rangeValuePattern = TryGetRangeValuePattern(editElement.get()))
    {
        winrt::check_hresult(rangeValuePattern->SetValue(value));
        return;
    }

    auto const editValuePattern = TryGetValuePattern(editElement.get());
    Assert::IsNotNull(editValuePattern.get(), L"Editable value target did not expose ValuePattern.");
    setTextValue(editValuePattern.get());
}

inline double ReadNumericElementValue(
    IUIAutomation* automation,
    IUIAutomationElement* element)
{
    auto const readFromValuePattern =
        [](IUIAutomationValuePattern* valuePattern) -> double
    {
        BSTR valueText = nullptr;
        winrt::check_hresult(valuePattern->get_CurrentValue(&valueText));
        auto const freeValueText = wil::scope_exit([&]() noexcept
                                                   { ::SysFreeString(valueText); });

        return valueText != nullptr ? std::wcstod(valueText, nullptr) : 0.0;
    };

    if (auto const rangeValuePattern = TryGetRangeValuePattern(element))
    {
        double currentValue = 0.0;
        winrt::check_hresult(rangeValuePattern->get_CurrentValue(&currentValue));
        return currentValue;
    }

    if (auto const valuePattern = TryGetValuePattern(element))
    {
        return readFromValuePattern(valuePattern.get());
    }

    auto const spinnerElement = FindVisibleDescendantByControlType(
        automation,
        element,
        UIA_SpinnerControlTypeId);
    if (auto const rangeValuePattern = TryGetRangeValuePattern(spinnerElement.get()))
    {
        double currentValue = 0.0;
        winrt::check_hresult(rangeValuePattern->get_CurrentValue(&currentValue));
        return currentValue;
    }

    auto const editElement = FindVisibleDescendantByControlType(
        automation,
        element,
        UIA_EditControlTypeId);
    Assert::IsNotNull(editElement.get(), L"Element did not expose a readable numeric value target.");

    if (auto const rangeValuePattern = TryGetRangeValuePattern(editElement.get()))
    {
        double currentValue = 0.0;
        winrt::check_hresult(rangeValuePattern->get_CurrentValue(&currentValue));
        return currentValue;
    }

    auto const editValuePattern = TryGetValuePattern(editElement.get());
    Assert::IsNotNull(editValuePattern.get(), L"Readable numeric value target did not expose ValuePattern.");
    return readFromValuePattern(editValuePattern.get());
}

inline ToggleState WaitForToggleState(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    ToggleState expectedState,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<ToggleState>(
        ToggleState_Indeterminate,
        timeout,
        [automation, root, automationId, expectedState]()
        {
            if (auto element = FindDescendantByAutomationId(automation, root, automationId))
            {
                auto const state = ReadToggleState(element.get());
                if (state == expectedState)
                {
                    return state;
                }
            }

            return ToggleState_Indeterminate;
        },
        [expectedState](ToggleState const state)
        {
            return state == expectedState;
        });
}

inline double WaitForNumericElementValue(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    double expectedValue,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<double>(
        -1.0,
        timeout,
        [automation, root, automationId, expectedValue]()
        {
            if (auto element = FindDescendantByAutomationId(automation, root, automationId))
            {
                auto const value = ReadNumericElementValue(automation, element.get());
                if (std::abs(value - expectedValue) <= 0.001)
                {
                    return value;
                }
            }

            return -1.0;
        },
        [expectedValue](double const value)
        {
            return std::abs(value - expectedValue) <= 0.001;
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForEnabledDescendantByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<wil::com_ptr_nothrow<IUIAutomationElement>>(
        nullptr,
        timeout,
        [automation, root, automationId]()
        {
            if (auto element = FindDescendantByAutomationId(automation, root, automationId))
            {
                if (IsElementEnabled(element.get()))
                {
                    return element;
                }
            }

            return wil::com_ptr_nothrow<IUIAutomationElement>{};
        },
        [](wil::com_ptr_nothrow<IUIAutomationElement> const& element)
        {
            return static_cast<bool>(element);
        });
}

inline bool WaitForElementEnabledState(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    bool expectedEnabled,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<bool>(
        false,
        timeout,
        [automation, root, automationId, expectedEnabled]()
        {
            if (auto element = FindDescendantByAutomationId(automation, root, automationId))
            {
                return IsElementEnabled(element.get()) == expectedEnabled;
            }

            return false;
        },
        [](bool const ready)
        {
            return ready;
        });
}

inline bool WaitForDescendantToDisappearByAutomationId(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::wstring_view automationId,
    std::chrono::milliseconds timeout)
{
    return WaitForObservedValue<bool>(
        false,
        timeout,
        [automation, root, automationId]()
        {
            return !FindDescendantByAutomationId(automation, root, automationId);
        },
        [](bool const disappeared)
        {
            return disappeared;
        });
}

inline wil::com_ptr_nothrow<IUIAutomationElement> WaitForSettingsNavigationItem(
    IUIAutomation* automation,
    IUIAutomationElement* root,
    std::chrono::milliseconds automationIdTimeout = std::chrono::seconds(10),
    std::chrono::milliseconds fallbackTimeout = std::chrono::seconds(5))
{
    auto settingsNavItem = WaitForDescendantByAutomationId(
        automation,
        root,
        L"SettingsNavItem",
        automationIdTimeout);
    if (!settingsNavItem)
    {
        settingsNavItem = WaitForDescendantByName(
            automation,
            root,
            L"SettingsNavItem",
            fallbackTimeout);
    }
    if (!settingsNavItem)
    {
        settingsNavItem = WaitForDescendantByName(
            automation,
            root,
            L"Settings",
            fallbackTimeout);
    }

    return settingsNavItem;
}
} // namespace Stereo2Spatial::Tests
