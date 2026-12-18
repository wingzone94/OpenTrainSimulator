#include "Drive/SelectScenario.h"
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include "Windows/HideWindowsPlatformTypes.h"

bool OTLocal::Pick(std::string& Path) {
    WCHAR File[4096] = {};
    OPENFILENAMEW Dialog = {};
    Dialog.lStructSize = sizeof(Dialog);
    Dialog.lpstrFilter = L"BVE (*.txt)\0*.txt\0\0";
    Dialog.lpstrFile = File;
    Dialog.nMaxFile = UE_ARRAY_COUNT(File);
    Dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT | OFN_NODEREFERENCELINKS;
    if (!GetOpenFileNameW(&Dialog)) return false;
    FString Selected(File);
    FPaths::NormalizeFilename(Selected);
    Path = TCHAR_TO_UTF8(*Selected);
    return true;
}
