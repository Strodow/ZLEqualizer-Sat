// Copyright (C) 2025 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#include "saturation_curve_display.hpp"
#include "../../dsp/saturation/saturation.hpp"

namespace zlpanel {
    SaturationCurveDisplay::SaturationCurveDisplay(PluginProcessor& p, zlgui::UIBase& base) :
        p_ref_(p), base_(base) {
        setInterceptsMouseClicks(false, false);
    }

    SaturationCurveDisplay::~SaturationCurveDisplay() = default;

    void SaturationCurveDisplay::paint(juce::Graphics& g) {
        auto bound = getLocalBounds().toFloat();
        const auto padding = base_.getFontSize() * 0.2f;
        bound.reduce(padding, padding);

        g.setColour(base_.getColourByIdx(zlgui::kBackgroundColour).withAlpha(0.5f));
        g.fillRoundedRectangle(bound, padding);

        g.setColour(base_.getColourByIdx(zlgui::kGridColour));
        g.drawRoundedRectangle(bound, padding, 1.0f);

        // Draw axes
        g.drawLine(bound.getX(), bound.getCentreY(), bound.getRight(), bound.getCentreY(), 1.0f);
        g.drawLine(bound.getCentreX(), bound.getY(), bound.getCentreX(), bound.getBottom(), 1.0f);

        g.setColour(base_.getColourByIdx(zlgui::kPreColour));
        g.strokePath(curve_path_, juce::PathStrokeType(1.5f));
    }

    void SaturationCurveDisplay::updateBand() {
        if (base_.getSelectedBand() < zlp::kBandNum) {
            const auto band_s = std::to_string(base_.getSelectedBand());
            type_ptr_ = p_ref_.parameters_.getRawParameterValue(zlp::PSatType::kID + band_s);
            drive_ptr_ = p_ref_.parameters_.getRawParameterValue(zlp::PSatDrive::kID + band_s);
            mix_ptr_ = p_ref_.parameters_.getRawParameterValue(zlp::PSatMix::kID + band_s);
            updateCurve();
        } else {
            type_ptr_ = nullptr;
            drive_ptr_ = nullptr;
            mix_ptr_ = nullptr;
            curve_path_.clear();
            repaint();
        }
    }

    void SaturationCurveDisplay::repaintCallBackSlow() {
        if (type_ptr_ && drive_ptr_ && mix_ptr_) {
            const auto type = type_ptr_->load(std::memory_order::relaxed);
            const auto drive = drive_ptr_->load(std::memory_order::relaxed);
            const auto mix = mix_ptr_->load(std::memory_order::relaxed);

            if (c_type_ != type || c_drive_ != drive || c_mix_ != mix) {
                c_type_ = type;
                c_drive_ = drive;
                c_mix_ = mix;
                updateCurve();
            }
        }
    }

    void SaturationCurveDisplay::updateCurve() {
        if (!type_ptr_ || !drive_ptr_ || !mix_ptr_) {
            return;
        }

        const auto type = static_cast<int>(std::round(type_ptr_->load(std::memory_order::relaxed)));
        const auto drive_db = drive_ptr_->load(std::memory_order::relaxed);
        const auto mix = mix_ptr_->load(std::memory_order::relaxed) / 100.0f;

        zldsp::saturation::Waveshaper<float> waveshaper;
        waveshaper.setParameters(static_cast<zldsp::saturation::Type>(type), drive_db, mix * 100.0f, false);

        const auto bound = getLocalBounds().toFloat();
        const auto padding = base_.getFontSize() * 0.2f;
        const auto draw_bound = bound.reduced(padding, padding);

        curve_path_.clear();

        const int num_points = static_cast<int>(draw_bound.getWidth());
        if (num_points <= 0) return;

        bool first = true;
        for (int i = 0; i < num_points; ++i) {
            const float x_norm = (static_cast<float>(i) / static_cast<float>(num_points - 1)) * 2.0f - 1.0f;

            kfr::vec<float, 1> x_vec = {x_norm};
            kfr::vec<float, 1> y_vec = waveshaper.process(x_vec);
            const float y_val = y_vec[0];
            const float y_norm = std::clamp(y_val, -1.0f, 1.0f);

            const float x_pos = draw_bound.getX() + (x_norm + 1.0f) * 0.5f * draw_bound.getWidth();
            const float y_pos = draw_bound.getBottom() - (y_norm + 1.0f) * 0.5f * draw_bound.getHeight();

            if (first) {
                curve_path_.startNewSubPath(x_pos, y_pos);
                first = false;
            } else {
                curve_path_.lineTo(x_pos, y_pos);
            }
        }

        repaint();
    }
}
