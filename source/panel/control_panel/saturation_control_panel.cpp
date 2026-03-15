// Copyright (C) 2025 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#include "saturation_control_panel.hpp"
#include "BinaryData.h"

namespace zlpanel {
    SaturationControlPanel::SaturationControlPanel(PluginProcessor& p,
                                                   zlgui::UIBase& base,
                                                   const multilingual::TooltipHelper& tooltip_helper) :
        p_ref_(p), base_(base), updater_(),
        control_background_(base),
        type_box_(zlp::PSatType::kChoices, base, "Saturation Type"),
        dc_filter_drawable_(juce::Drawable::createFromImageData(BinaryData::phase_svg,
                                                                BinaryData::phase_svgSize)), // Reusing phase icon for DC block
        dc_filter_button_(base, dc_filter_drawable_.get(), dc_filter_drawable_.get(), "DC Filter"),
        drive_slider_("Drive", base, "Saturation Drive (dB)"),
        mix_slider_("Mix", base, "Saturation Mix (%)"),
        curve_display_(p, base) {

        control_background_.setBufferedToImage(true);
        addAndMakeVisible(control_background_);

        const auto popup_option =
            juce::PopupMenu::Options().withPreferredPopupDirection(juce::PopupMenu::Options::PopupDirection::upwards);
        type_box_.getLAF().setOption(popup_option);
        type_box_.setBufferedToImage(true);
        addAndMakeVisible(type_box_);

        dc_filter_button_.setImageAlpha(.5f, .75f, 1.f, 1.f);
        dc_filter_button_.setBufferedToImage(true);
        addAndMakeVisible(dc_filter_button_);

        drive_slider_.setBufferedToImage(true);
        addAndMakeVisible(drive_slider_);

        mix_slider_.setBufferedToImage(true);
        addAndMakeVisible(mix_slider_);

        curve_display_.setBufferedToImage(true);
        addAndMakeVisible(curve_display_);

        setInterceptsMouseClicks(false, true);
    }

    SaturationControlPanel::~SaturationControlPanel() = default;

    int SaturationControlPanel::getIdealWidth() const {
        const auto font_size = base_.getFontSize();
        const auto slider_width = getSliderWidth(font_size);
        const auto small_slider_width = getSmallSliderWidth(font_size);
        const auto padding = getPaddingSize(font_size);

        return 4 * padding + 2 * slider_width + 2 * small_slider_width; // Make it match RightControlPanel roughly
    }

    void SaturationControlPanel::resized() {
        const auto font_size = base_.getFontSize();
        const auto slider_width = getSliderWidth(font_size);
        const auto slider_height = getSliderHeight(font_size);
        const auto button_height = getButtonSize(font_size);
        const auto padding = getPaddingSize(font_size);

        auto bound = getLocalBounds();
        control_background_.setBounds(bound);

        bound.reduce(padding + padding / 2, padding);

        auto top_bound = bound.removeFromTop(button_height);
        dc_filter_button_.setBounds(top_bound.removeFromLeft(button_height));
        top_bound.removeFromLeft(padding);
        type_box_.setBounds(top_bound.removeFromLeft(slider_width * 2 - button_height));

        const auto h_padding = (bound.getHeight() - 2 * slider_height) / 4;
        {
            auto temp_bound = bound.removeFromLeft(slider_width);
            temp_bound.removeFromBottom(h_padding);
            mix_slider_.setBounds(temp_bound.removeFromBottom(slider_height));
            temp_bound.removeFromBottom(2 * h_padding);
            drive_slider_.setBounds(temp_bound.removeFromBottom(slider_height));
        }

        bound.removeFromLeft(padding);
        curve_display_.setBounds(bound);

        const auto dragging_distance = getSliderDraggingDistance(font_size);
        drive_slider_.setMouseDragSensitivity(dragging_distance);
        mix_slider_.setMouseDragSensitivity(dragging_distance);
    }

    void SaturationControlPanel::repaintCallBackSlow() {
        updater_.updateComponents();
        curve_display_.repaintCallBackSlow();
    }

    void SaturationControlPanel::updateBand() {
        if (base_.getSelectedBand() < zlp::kBandNum) {
            const auto band_s = std::to_string(base_.getSelectedBand());

            type_attachment_ = std::make_unique<zlgui::attachment::ComboBoxAttachment<true>>(
                type_box_.getBox(), p_ref_.parameters_, zlp::PSatType::kID + band_s, updater_);

            dc_filter_attachment_ = std::make_unique<zlgui::attachment::ButtonAttachment<true>>(
                dc_filter_button_.getButton(), p_ref_.parameters_, zlp::PSatDCFilter::kID + band_s, updater_);

            drive_attachment_ = std::make_unique<zlgui::attachment::SliderAttachment<true>>(
                drive_slider_.getSlider(), p_ref_.parameters_, zlp::PSatDrive::kID + band_s, updater_);
            drive_slider_.setComponentID(zlp::PSatDrive::kID + band_s);

            mix_attachment_ = std::make_unique<zlgui::attachment::SliderAttachment<true>>(
                mix_slider_.getSlider(), p_ref_.parameters_, zlp::PSatMix::kID + band_s, updater_);
            mix_slider_.setComponentID(zlp::PSatMix::kID + band_s);
        } else {
            type_attachment_.reset();
            dc_filter_attachment_.reset();
            drive_attachment_.reset();
            mix_attachment_.reset();
        }
        curve_display_.updateBand();
    }
}
