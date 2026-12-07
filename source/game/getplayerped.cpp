#include "game/game.h"
#include "game/playerped.h"

// 0x00001010
CPed* CGame::GetPlayerPed()
{
    if (!m_pPlayerPed)
        m_pPlayerPed = new CPed;
    return m_pPlayerPed;
}
