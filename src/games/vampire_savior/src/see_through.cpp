// SPDX-License-Identifier: GPL-3.0-only
//
// Vampire Savior: the fighters' shadows and what the game draws as a mesh, half there (video/see_through.h). Only the
// picture: the game runs the same.
#include "modes.h"

#include "machine.h"
#include "../../../video/see_through.h"

namespace cps2recomp {

namespace {
    // The life bars, as glass: what a player has left (the frame's fill, a green that pulses), what comes back (white) and what
    // is lost (reds that move), each over the stage and the portrait in its own colour alone. The board has a mesh of black
    // dots over the green, changing places every frame: a veil half as dark. All in colour set 0, like the panel's other parts
    uint8_t BarGlass(uint32_t tile, uint16_t attributes, uint8_t pen) {
        if (tile < 0x13C00 || tile > 0x13E2F || (attributes & 0x1F) != 0) {
            return 0;
        }
        constexpr uint8_t kVeil = native_video::kGlassVeil, kGreen = 32, kWhite = 22, kRed = 19;
        const auto colour = [](uint8_t p) -> uint8_t { return p >= 1 && p <= 3 ? kRed : p == 7 ? kWhite : 0; };
        if (tile >= 0x13E10 && tile <= 0x13E1A) { // the frame, whose fill is the green
            return pen == 8 ? kGreen : 0;
        }
        if (tile >= 0x13E00) { // (the mesh, and past its end one of the others)
            return pen == 0 || pen == 15 ? kVeil : colour(pen);
        }
        return (tile <= 0x13C4F || (tile >= 0x13C80 && tile <= 0x13C86)) && pen != 15 ? colour(pen) : 0;
    }
} // namespace

void SeeThroughBeforeFrame(Machine &machine) {
    static constexpr auto kShadow = [](uint32_t tile, uint16_t attributes) { return IsShadow(tile, attributes); };
    machine.video.seeThroughBlack = true;
    machine.video.seeThrough = FeatureOn("soft_shadows") ? +kShadow : nullptr;
    machine.video.seeThroughPercent = 65;
    machine.video.glass = BarGlass;
    machine.video.SetSmoothMeshes(FeatureOn("smooth_meshes"));
}

void RegisterSeeThrough() {
    // (what the gauges at the bottom have not got yet, a piece for each pixel of it: too narrow at its end to be told)
    native_video::MeshTiles::KnownOnes().push_back({0x13EAD, 0x13EAD, 0});
    native_video::MeshTiles::KnownOnes().push_back({0x13EB0, 0x13EDF, 0});
    // (... and where the first player's energy ends within a tile, by a pixel each)
    native_video::MeshTiles::KnownOnes().push_back({0x13C50, 0x13C7F, 6});
    // (the red curtain between screens: its columns fade in by more and more dots, set by no pattern)
    for (const uint32_t tile : {0x2FBBFu, 0x2FBCEu, 0x2FBCFu, 0x2FBDEu, 0x2FBDFu, 0x2FBFEu, 0x2FBFFu, 0x2FC0Eu, 0x2FC0Fu,
                                0x2FC1Au, 0x2FC1Bu, 0x2FC1Cu, 0x2FC1Du, 0x2FC1Fu, 0x2FC2Au}) {
        native_video::MeshTiles::KnownOnes().push_back({tile, tile, native_video::MeshTiles::kEven});
    }
    TheGame().features.push_back({"soft_shadows", "Display", "See-through shadows",
                                  "The fighters' shadows are black and see-through: the floor is seen under them. The board can only draw them solid, in a colour of each stage's.",
                                  kFeatureEnhanced});
    TheGame().features.push_back({"smooth_meshes", "Display", "Real transparency",
                                  "What the game draws as a mesh of dots, to look see-through, is drawn whole and really see-through.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
