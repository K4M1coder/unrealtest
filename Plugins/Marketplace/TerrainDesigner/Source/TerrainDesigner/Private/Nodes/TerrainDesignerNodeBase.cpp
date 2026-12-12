// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerNodeBase.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Misc/Crc.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerNodeBase"

const FName UTerrainDesignerNodeBase::OutputPinName(TEXT("Out"));
const FName UTerrainDesignerNodeBase::InputPinName(TEXT("In"));
const FName UTerrainDesignerNodeBase::MaskPinName(TEXT("Mask"));

FText UTerrainDesignerNodeBase::GetMenuCategory() const
{
    return LOCTEXT("DefaultCategory", "Terrain");
}

FText UTerrainDesignerNodeBase::GetTerrainNodeTitle() const
{
    return GetClass()->GetDisplayNameText();
}

FText UTerrainDesignerNodeBase::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
    const FText Title = GetTerrainNodeTitle();
    if (bViewLocked && TitleType == ENodeTitleType::FullTitle)
    {
        return FText::Format(LOCTEXT("LockedTitle", "{0}  [View]"), Title);
    }
    return Title;
}

FLinearColor UTerrainDesignerNodeBase::GetNodeTitleColor() const
{
    return bViewLocked ? FLinearColor(0.95f, 0.55f, 0.1f) : GetCategoryColor();
}

bool UTerrainDesignerNodeBase::IsMaskOutput(int32 OutputIndex) const
{
    const TArray<FTerrainPinDesc> Outputs = GetOutputPins();
    return Outputs.IsValidIndex(OutputIndex) && Outputs[OutputIndex].bIsMask;
}

FName UTerrainDesignerNodeBase::GetOpOutputName(int32 OutputIndex) const
{
    const TArray<FTerrainPinDesc> Outputs = GetOutputPins();
    return Outputs.IsValidIndex(OutputIndex) ? Outputs[OutputIndex].Name : OutputPinName;
}

uint32 UTerrainDesignerNodeBase::ComputeParamHash() const
{
    uint32 Hash = GetTypeHash(GetClass()->GetPathName());
    for (TFieldIterator<FProperty> It(GetClass()); It; ++It)
    {
        const FProperty* Property = *It;
        if (!Property->HasAnyPropertyFlags(CPF_Edit) || Property->HasAnyPropertyFlags(CPF_Transient))
        {
            continue;
        }
        FString Value;
        Property->ExportTextItem_InContainer(Value, this, nullptr, nullptr, PPF_None);
        Hash = FCrc::StrCrc32(*Value, Hash);
        Hash = HashCombine(Hash, GetTypeHash(Property->GetFName()));
    }
    return Hash;
}

UEdGraphPin* UTerrainDesignerNodeBase::FindInputPin(FName PinName) const
{
    for (UEdGraphPin* Pin : Pins)
    {
        if (Pin && Pin->Direction == EGPD_Input && Pin->PinName == PinName)
        {
            return Pin;
        }
    }
    return nullptr;
}

bool UTerrainDesignerNodeBase::NeedsPinReconstruction() const
{
    TArray<TPair<FName, EEdGraphPinDirection>> Expected;
    for (const FTerrainPinDesc& Desc : GetInputPins())
    {
        Expected.Add({ Desc.Name, EGPD_Input });
    }
    for (const FTerrainPinDesc& Desc : GetOutputPins())
    {
        Expected.Add({ Desc.Name, EGPD_Output });
    }

    if (Expected.Num() != Pins.Num())
    {
        return true;
    }
    for (int32 I = 0; I < Pins.Num(); ++I)
    {
        if (!Pins[I] || Pins[I]->PinName != Expected[I].Key || Pins[I]->Direction != Expected[I].Value)
        {
            return true;
        }
    }
    return false;
}

void UTerrainDesignerNodeBase::AllocateDefaultPins()
{
    for (const FTerrainPinDesc& Desc : GetInputPins())
    {
        CreatePin(EGPD_Input, TerrainDesignerPinCategories::Height,
            Desc.bIsMask ? TerrainDesignerPinCategories::MaskSubCategory : NAME_None, Desc.Name);
    }
    for (const FTerrainPinDesc& Desc : GetOutputPins())
    {
        CreatePin(EGPD_Output, TerrainDesignerPinCategories::Height,
            Desc.bIsMask ? TerrainDesignerPinCategories::MaskSubCategory : NAME_None, Desc.Name);
    }
}

// Rebuilds pins from the current layout and keeps links: matched by name,
// otherwise by position among pins of the same direction. This migrates
// graphs saved with older pin names.
void UTerrainDesignerNodeBase::ReconstructNode()
{
    Modify();

    TArray<UEdGraphPin*> OldPins = MoveTemp(Pins);
    Pins.Reset();
    AllocateDefaultPins();

    TSet<UEdGraphPin*> UsedOldPins;
    auto CollectByDirection = [](const TArray<UEdGraphPin*>& Source, EEdGraphPinDirection Direction)
    {
        TArray<UEdGraphPin*> Result;
        for (UEdGraphPin* Pin : Source)
        {
            if (Pin && Pin->Direction == Direction)
            {
                Result.Add(Pin);
            }
        }
        return Result;
    };

    for (const EEdGraphPinDirection Direction : { EGPD_Input, EGPD_Output })
    {
        const TArray<UEdGraphPin*> NewSide = CollectByDirection(Pins, Direction);
        const TArray<UEdGraphPin*> OldSide = CollectByDirection(OldPins, Direction);

        // Pass 1: by name.
        for (UEdGraphPin* NewPin : NewSide)
        {
            for (UEdGraphPin* OldPin : OldSide)
            {
                if (!UsedOldPins.Contains(OldPin) && OldPin->PinName == NewPin->PinName)
                {
                    NewPin->MovePersistentDataFromOldPin(*OldPin);
                    UsedOldPins.Add(OldPin);
                    break;
                }
            }
        }
        // Pass 2: by position for renamed pins.
        for (int32 Index = 0; Index < NewSide.Num() && Index < OldSide.Num(); ++Index)
        {
            UEdGraphPin* NewPin = NewSide[Index];
            UEdGraphPin* OldPin = OldSide[Index];
            if (!UsedOldPins.Contains(OldPin) && NewPin->LinkedTo.IsEmpty())
            {
                const bool bNameTakenByAnother = NewSide.ContainsByPredicate(
                    [OldPin](const UEdGraphPin* Pin) { return Pin->PinName == OldPin->PinName; });
                if (!bNameTakenByAnother)
                {
                    NewPin->MovePersistentDataFromOldPin(*OldPin);
                    UsedOldPins.Add(OldPin);
                }
            }
        }
    }

    for (UEdGraphPin* OldPin : OldPins)
    {
        if (OldPin)
        {
            OldPin->BreakAllPinLinks();
            DestroyPin(OldPin);
        }
    }
}

#if WITH_EDITOR
void UTerrainDesignerNodeBase::PostInitProperties()
{
    Super::PostInitProperties();

    // Freshly created nodes (menu, paste, duplicate) already use meters.
    // Loaded nodes keep the serialized value (0 when saved before versioning).
    if (!HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject | RF_NeedLoad | RF_WasLoaded))
    {
        UnitsVersion = CurrentUnitsVersion;
    }
}

bool UTerrainDesignerNodeBase::MigrateUnits(float TerrainScaleMeters)
{
    if (UnitsVersion >= CurrentUnitsVersion)
    {
        return false;
    }
    Modify();
    MigrateRelativeUnitsToMeters(TerrainScaleMeters);
    UnitsVersion = CurrentUnitsVersion;
    return true;
}

void UTerrainDesignerNodeBase::PostEditChangeProperty(
    FPropertyChangedEvent& PropertyChangedEvent
)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);

    // Lets the asset editor re-evaluate the preview.
    if (UEdGraph* Graph = GetGraph())
    {
        Graph->NotifyGraphChanged();
    }
}
#endif

#undef LOCTEXT_NAMESPACE
