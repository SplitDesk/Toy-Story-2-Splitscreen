#pragma once
// The perspective view window of one split-screen view.
//
// The window is the half-extent of the picture at distance 1: the tangent of
// half the field of view, x across and y down. The game's picture is made for
// a 4:3 screen: y = tan(fov / 2) and x = y / 0.75. Each view keeps that 4:3
// picture as its reference:
// - a view from 4:3 up to the screen's width keeps the vertical field of view
//   and widens horizontally, as a widescreen fix does for the full screen;
// - a view wider than the screen (stacked split) takes the geometric mean of
//   keeping the full-screen horizontal field of view (cropped top and bottom)
//   and keeping the vertical one (wider at the sides);
// - a view narrower than 4:3 (side by side) keeps the 4:3 horizontal field of
//   view and extends vertically.

namespace ts2 {

struct ViewWindow {
    float x = 0, y = 0;
};

// `base` is the 4:3 picture's x, `viewAspect` and `screenAspect` are width /
// height of the view and of the screen, and `fovFactor` scales the result
// (1 for none).
ViewWindow computeViewWindow(float base, float viewAspect, float screenAspect, float fovFactor);

}  // namespace ts2
