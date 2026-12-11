#include "types.h"

#include "constants/file.h"

#include "battle.h"
#include "overlay.h"

void ServerFieldConditionCheck(void *bw, struct BattleStruct *sp)
{
    u32 ovyId, offset;

    void (*internalFunc)(void *bw, struct BattleStruct *sp);

    ovyId = OVERLAY_SERVERFIELDCONDITIONCHECK;
    offset = 0x023C0400 | 1;
    HandleLoadOverlay(ovyId, 2);
    internalFunc = (void (*)(void *bw, struct BattleStruct *sp))(offset);
    internalFunc(bw, sp);
    UnloadOverlayByID(ovyId);
}
