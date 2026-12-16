#pragma once

/* Measured left, middle and right positions on GPIO34. */
#define POT_LEFT_ADC 4095
#define POT_MIDDLE_ADC 3400
#define POT_RIGHT_ADC 0
#define POT_SAMPLES 31
#define POT_TOLERANCE 64
#define POT_MIN_AGREE 24

#if !(POT_LEFT_ADC > POT_MIDDLE_ADC && POT_MIDDLE_ADC > POT_RIGHT_ADC)
#error "Calibration must decrease from left through middle to right"
#endif

/* Only average samples close to this batch's median. Never mix positions. */
static inline int soil_filtered_raw(int samples[POT_SAMPLES])
{
    for (int i = 1; i < POT_SAMPLES; ++i) {
        int value = samples[i];
        int j = i;
        while (j > 0 && samples[j - 1] > value) {
            samples[j] = samples[j - 1];
            --j;
        }
        samples[j] = value;
    }

    int median = samples[POT_SAMPLES / 2];
    int count = 0, sum = 0;
    for (int i = 0; i < POT_SAMPLES; ++i) {
        int delta = samples[i] - median;
        if (delta >= -POT_TOLERANCE && delta <= POT_TOLERANCE) {
            sum += samples[i];
            ++count;
        }
    }
    return count >= POT_MIN_AGREE ? (sum + count / 2) / count : -1;
}

static inline float soil_percent(int raw)
{
    float percent;
    if (raw >= POT_MIDDLE_ADC) {
        percent = 50.0f * (POT_LEFT_ADC - raw) / (POT_LEFT_ADC - POT_MIDDLE_ADC);
    } else {
        percent = 50.0f + 50.0f * (POT_MIDDLE_ADC - raw) / (POT_MIDDLE_ADC - POT_RIGHT_ADC);
    }
    if (percent <= 0.0f) return 0.0f;
    if (percent > 100.0f) return 100.0f;
    return percent;
}
