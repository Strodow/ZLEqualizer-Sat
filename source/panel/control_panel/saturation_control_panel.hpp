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
#include "../helper/helper.hpp"
#include "../multilingual/tooltip_helper.hpp"

#include "control_background.hpp"
#include "saturation_curve_display.hpp"

namespace zlpanel {
    class SaturationControlPanel final : public juce::Component {
    public:
        explicit SaturationControlPanel(PluginProcessor& p, zlgui::UIBase& base,
                                        const multilingual::TooltipHelper& tooltip_helper);

        ~SaturationControlPanel() override;

        int getIdealWidth() const;

        void resized() override;

        void repaintCallBackSlow();

        void updateBand();

    private:
        PluginProcessor& p_ref_;
        zlgui::UIBase& base_;
        zlgui::attachment::ComponentUpdater updater_;

        ControlBackground control_background_;

        zlgui::combobox::CompactCombobox type_box_;
        std::unique_ptr<zlgui::attachment::ComboBoxAttachment<true>> type_attachment_;

        const std::unique_ptr<juce::Drawable> dc_filter_drawable_;
        zlgui::button::ClickButton dc_filter_button_;
        std::unique_ptr<zlgui::attachment::ButtonAttachment<true>> dc_filter_attachment_;

        zlgui::slider::CompactLinearSlider<true, true, true> drive_slider_;
        std::unique_ptr<zlgui::attachment::SliderAttachment<true>> drive_attachment_;

        zlgui::slider::CompactLinearSlider<true, true, true> mix_slider_;
        std::unique_ptr<zlgui::attachment::SliderAttachment<true>> mix_attachment_;

        SaturationCurveDisplay curve_display_;
    };
}
