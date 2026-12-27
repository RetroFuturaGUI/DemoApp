#pragma once
#include "Lasagna.hpp"
#include "IncludeHelper.hpp"
#include <vector>

namespace DemoApp
{
    /// @brief Lays a test scene's root Lasagna out as a preview and its controls: side by side while the scene is wider than
    ///        tall, the preview above the controls while it is taller than wide (a phone held upright, or a narrow window)
    class OrientationLayout
    {
    public:
        enum class Orientation : u32
        {
            Unknown,
            Landscape,
            Portrait
        };

        /// @param landscapeShare, portraitShare How much of the scene the preview takes along the axis it shares with the
        ///        controls, 0 to 1, side by side and stacked. Stacked the controls want more, their rows being short
        /// @param margin The margin around both, as a share of the scene on each side
        OrientationLayout(const f32 landscapeShare, const f32 portraitShare, const f32 margin);

        /// @brief Lays the root Lasagna out for the scene's size, when the orientation changed since the last call (or on the
        ///        first). Call it as the scene loads and each frame after
        void Update(RetroFuturaGUI::Lasagna* rootLasagna, const RetroFuturaGUI::Vector2& sceneSize);

        Orientation GetOrientation() const;

        /// @brief The root Lasagna's rows and columns before the first Update, as its markup should start with them, landscape
        std::vector<f32> GetTracks(const Orientation orientation, const bool isRows) const;

    private:
        f32
            _landscapeShare { 0.6f },
            _portraitShare { 0.45f },
            _margin { 0.02f };

        Orientation _orientation { Orientation::Unknown };

        //Lasagna takes no track of size 0, so a track that should vanish keeps a sliver too thin to see
        static constexpr f32 HingeTrack { 0.0001f };
    };
}