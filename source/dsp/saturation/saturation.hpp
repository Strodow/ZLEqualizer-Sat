// Copyright (C) 2025 - zsliu98
// This file is part of ZLEqualizer
//
// ZLEqualizer is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License Version 3 as published by the Free Software Foundation.
//
// ZLEqualizer is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License along with ZLEqualizer. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <kfr/all.hpp>
#include <vector>
#include <cmath>

namespace zldsp {
namespace saturation {

    enum class Type {
        Soft,
        Hard,
        Convex,
        Asymmetric,
        Concave,
        Foldback
    };

    template <typename FloatType>
    class Waveshaper {
    public:
        Waveshaper() = default;
        ~Waveshaper() = default;

        void prepare(double sampleRate, int maximumExpectedSamplesPerBlock) {
            std::ignore = sampleRate;
            std::ignore = maximumExpectedSamplesPerBlock;
            m_processBuffer.resize(kfr::vector_width<FloatType> * 4);
            reset();
        }

        void reset() {
            m_dcBlockerState = 0.0;
            std::fill(m_prevX.begin(), m_prevX.end(), 0.0);
            std::fill(m_prevY.begin(), m_prevY.end(), 0.0);
        }

        void setParameters(Type type, FloatType drive_dB, FloatType mix_percent, bool dcFilter) {
            m_type = type;
            m_driveGain = std::pow(FloatType(10.0), drive_dB / FloatType(20.0));
            // Compensate output to keep perceived volume roughly similar
            m_makeupGain = FloatType(1.0) / std::sqrt(m_driveGain);
            m_mix = mix_percent / FloatType(100.0);
            m_dcFilterEnabled = dcFilter;
        }

        void process(std::span<FloatType*> pointers, size_t num_samples) {
            for (size_t chan = 0; chan < pointers.size(); ++chan) {
                if (chan >= m_prevX.size()) break; // Safety bound check
                FloatType* data = pointers[chan];
                size_t processed = 0;
                while (processed < num_samples) {
                    const size_t process_size = std::min(num_samples - processed, static_cast<size_t>(kfr::vector_width<FloatType> * 4));

                    auto univec = kfr::make_univector(data + processed, process_size);
                    auto shaped = kfr::make_univector(m_processBuffer.data(), process_size);

                    auto driven = univec * m_driveGain;

                    switch (m_type) {
                        case Type::Soft:
                            shaped = kfr::tanh(driven);
                            break;
                        case Type::Hard:
                            shaped = kfr::clamp(driven, FloatType(-1.0), FloatType(1.0));
                            break;
                        case Type::Convex:
                            shaped = driven / (FloatType(1.0) + kfr::abs(driven));
                            break;
                        case Type::Asymmetric: {
                            auto pos_shape = driven / (FloatType(1.0) + driven);
                            auto neg_shape = kfr::tanh(driven);
                            shaped = kfr::select(driven > FloatType(0), pos_shape, neg_shape);
                            break;
                        }
                        case Type::Concave:
                            shaped = kfr::select(driven > FloatType(0), FloatType(1.0), FloatType(-1.0)) * kfr::sqrt(kfr::abs(driven));
                            break;
                        case Type::Foldback:
                            shaped = kfr::sin(driven);
                            break;
                        default:
                            shaped = driven;
                            break;
                    }

                    shaped = shaped * m_makeupGain;

                    if (m_dcFilterEnabled) {
                        for (size_t i = 0; i < process_size; ++i) {
                            FloatType x = shaped[i];
                            FloatType y = x - m_prevX[chan] + m_R * m_prevY[chan];
                            m_prevX[chan] = x;
                            m_prevY[chan] = y;
                            shaped[i] = y;
                        }
                    }

                    univec = univec * (FloatType(1.0) - m_mix) + shaped * m_mix;
                    processed += process_size;
                }
            }
        }

        template <size_t N>
        kfr::vec<FloatType, N> process(const kfr::vec<FloatType, N>& input) {
            kfr::vec<FloatType, N> driven = input * m_driveGain;
            kfr::vec<FloatType, N> shaped;

            switch (m_type) {
                case Type::Soft:
                    // Simple soft clip: tanh
                    shaped = kfr::tanh(driven);
                    break;
                case Type::Hard:
                    // Hard clip
                    shaped = kfr::clamp(driven, FloatType(-1.0), FloatType(1.0));
                    break;
                case Type::Convex:
                    // x / (1 + |x|)
                    shaped = driven / (FloatType(1.0) + kfr::abs(driven));
                    break;
                case Type::Asymmetric:
                    // Asymmetric distortion (e.g., tube-like)
                    // x > 0: x / (1+x), x < 0: soft clip or just linear
                    {
                        auto positive = driven > FloatType(0);
                        auto pos_shape = driven / (FloatType(1.0) + driven);
                        auto neg_shape = kfr::tanh(driven);
                        shaped = kfr::select(positive, pos_shape, neg_shape);
                    }
                    break;
                case Type::Concave:
                    // Sign-preserving square root or similar for heavy squash
                    shaped = kfr::select(driven > FloatType(0), FloatType(1.0), FloatType(-1.0)) * kfr::sqrt(kfr::abs(driven));
                    break;
                case Type::Foldback:
                    // Simple foldback using sin
                    shaped = kfr::sin(driven);
                    break;
                default:
                    shaped = driven;
                    break;
            }

            // Apply makeup gain
            shaped = shaped * m_makeupGain;

            // DC Blocker (1-pole highpass)
            // y[n] = x[n] - x[n-1] + R * y[n-1]
            // We implement this serially for the vector block if enabled
            // Note: In vec process, we just apply it for the first channel's state as a simplification,
            // or we might skip it if we assume vec process is for single samples/graphs.
            if (m_dcFilterEnabled) {
                for (size_t i = 0; i < N; ++i) {
                    FloatType x = shaped[i];
                    FloatType y = x - m_prevX[0] + m_R * m_prevY[0];
                    m_prevX[0] = x;
                    m_prevY[0] = y;
                    shaped[i] = y;
                }
            }

            // Mix
            kfr::vec<FloatType, N> result = input * (FloatType(1.0) - m_mix) + shaped * m_mix;
            return result;
        }

    private:
        Type m_type{Type::Soft};
        FloatType m_driveGain{1.0};
        FloatType m_makeupGain{1.0};
        FloatType m_mix{1.0};
        bool m_dcFilterEnabled{true};

        // DC Blocker state (R ~ 0.995 for approx 20Hz cutoff at 44.1kHz)
        FloatType m_dcBlockerState{0.0};
        std::array<FloatType, 8> m_prevX{};
        std::array<FloatType, 8> m_prevY{};
        const FloatType m_R{0.995f};

        std::vector<FloatType> m_processBuffer;
    };

} // namespace saturation
} // namespace zldsp
