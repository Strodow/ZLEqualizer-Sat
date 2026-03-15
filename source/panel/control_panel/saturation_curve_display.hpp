// Copyright (C) 2025 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "../../PluginProcessor.hpp"
#include "../../gui/gui.hpp"

namespace zlpanel {
    class SaturationCurveDisplay final : public juce::Component {
    public:
        explicit SaturationCurveDisplay(PluginProcessor& p, zlgui::UIBase& base);

        ~SaturationCurveDisplay() override;

        void paint(juce::Graphics& g) override;

        void updateBand();

        void repaintCallBackSlow();

    private:
        PluginProcessor& p_ref_;
        zlgui::UIBase& base_;

        std::atomic<float>* type_ptr_{nullptr};
        std::atomic<float>* drive_ptr_{nullptr};
        std::atomic<float>* mix_ptr_{nullptr};

        float c_type_{-1.f};
        float c_drive_{-1.f};
        float c_mix_{-1.f};

        juce::Path curve_path_;

        void updateCurve();
    };
}
