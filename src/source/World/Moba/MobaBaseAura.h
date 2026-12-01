#pragma once

// MOBA: the round floor under the blacksmith (the vendor) of each base, which marks the healing zone. The server heals the champions of the team inside it by
// 20 % of their life, mana and shield every second (MobaBaseAura on the server); the client only draws it: a slightly raised stone disc with the city floor of
// Lorencia, a stone rim, carved symbols and a soft green glow in the carvings. The positions are the ones of the server (MobaLayout.json shops).
// Its textures come from tools/generar_piso_base_moba.py.
namespace World::Moba::BaseAura
{
    // Draws the two floors while the hero is in the arena. Call it right after the terrain, so everything else is drawn over them.
    void RenderFloor();
}
