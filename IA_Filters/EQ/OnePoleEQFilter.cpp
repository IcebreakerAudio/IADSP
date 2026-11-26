
#include "OnePoleEQFilter.hpp"

namespace IADSP
{

    template<typename Type>
    OnePoleEQFilter<Type>::OnePoleEQFilter(OnePoleEQFilterMode filterMode)
    {
        mode = filterMode;
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::setSampleRate(double newSampleRate)
    {
        sampleRate = static_cast<Type>(newSampleRate);
        iFs = static_cast<Type>(1.0) / sampleRate;
        maxFrequency = sampleRate * static_cast<Type>(0.49);

        prepared = true;

        update();
        reset();
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::setNumChannels(int channelsToUse)
    {
        y1.resize(static_cast<size_t>(channelsToUse));

        reset();
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::reset()
    {
        std::fill(y1.begin(), y1.end(), static_cast<Type>(0.0));
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::setMode(OnePoleEQFilterMode newMode)
    {
        mode = newMode;
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::setFrequency(Type newFreq)
    {
        frequency = newFreq;
        update();
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::setGainDB(Type newGain)
    {
        decibelChange = newGain;
        update();
    }

    template<typename Type>
    Type OnePoleEQFilter<Type>::processSample(Type input, int channel)
    {
        if(!prepared) {
            return input;
        }
        
        const auto ch = static_cast<size_t>(channel);

        auto y = y1[ch];
        auto x = (input - (y * a1)) * invA0;

        y1[ch] = x;

        if(mode == OnePoleEQFilterMode::LowPass)
        {
            x = (x + y) * w;
            x *= boost;
        }
        else
        {
            x = x - y;
            x *= boost;
        }

        return x;
    }

    template<typename Type>
    Type OnePoleEQFilter<Type>::getMagnitudeDb(Type frequencyHz) const noexcept
    {
        return static_cast<Type>(20.0) * std::log10(std::abs(static_cast<Type>(1.0) + getBandResponse(frequencyHz)));
    }

    template<typename Type>
    std::complex<Type> OnePoleEQFilter<Type>::getBandResponse(Type frequencyHz) const noexcept
    {
        if(!prepared) {
            return {};
        }

        const auto one = static_cast<Type>(1.0);
        const auto freqHz = std::max(frequencyHz, static_cast<Type>(1.0e-6));
        const auto omega = static_cast<Type>(2.0) * std::numbers::pi_v<Type> * freqHz * iFs;

        const std::complex<Type> zInv = std::polar(one, -omega);
        const std::complex<Type> uOverIn = invA0 / (one + invA0 * a1 * zInv);
        const std::complex<Type> yOverIn = zInv * uOverIn;

        std::complex<Type> hRaw;
        if(mode == OnePoleEQFilterMode::LowPass) {
            hRaw = w * (uOverIn + yOverIn);
        }
        else {
            hRaw = uOverIn - yOverIn;
        }

        return boost * hRaw;
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::update()
    {
        if(!prepared) {
            return;
        }
        
        const auto one = static_cast<Type>(1.0);
        const auto x = std::pow(base, decibelChange);
        const auto nominalOmega = std::tan(std::min(frequency, maxFrequency) * std::numbers::pi_v<Type> * iFs);

        if(mode == OnePoleEQFilterMode::LowPass) {
            w = nominalOmega / x;
        }
        else {
            w = nominalOmega * x;
        }

        boost = (x * x) - one;

        invA0 = one / (one + w);
        a1 = w - one;
    }

    template<typename Type>
    void OnePoleEQFilter<Type>::snapToZero()
    {
        const auto zero = static_cast<Type>(0.0);
        const auto min  = static_cast<Type>(1.0e-8);

        for(auto& x : y1) {
            if (! (x < -min || x > min)) {
                x = zero;
            }
        }
    }

    //==============================================================================
    template class OnePoleEQFilter<float>;
    template class OnePoleEQFilter<double>;

}