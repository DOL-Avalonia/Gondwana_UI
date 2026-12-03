#ifndef GONDWANA_CORE_UI_GONDWANAOVERLAY_H
#define GONDWANA_CORE_UI_GONDWANAOVERLAY_H

#include "SharedMemoryMap.h"

namespace Gondwana::Core::UI
{

class GondwanaOverlay
{
public:
    static void ApplySharedMemoryConfig(const SharedMemoryMap& config);
    static void Initialize();
    static void Render();
    static void ToggleSettingsWindow();
};

} // Gondwana::Core::UI

#endif // GONDWANA_CORE_UI_GONDWANAOVERLAY_H