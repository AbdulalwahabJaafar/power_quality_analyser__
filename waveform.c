

#include "waveform.h"

#include <math.h>    
#include <float.h>   
#include <stddef.h>  


static inline double get_voltage(const WaveformSample *sample, size_t offset)
{
    /* Cast to char* so pointer arithmetic is in bytes, not struct-sized steps */
    const char *byte_ptr = (const char *)sample + offset;
    return *(const double *)byte_ptr;
}


double compute_rms(const WaveformSample *base, int n, size_t offset)
{
    double sum_sq = 0.0;
    const WaveformSample *ptr = base;          

    for (int i = 0; i < n; i++, ptr++) {
        double v = get_voltage(ptr, offset);
        sum_sq += v * v;
    }

    return sqrt(sum_sq / (double)n);
}

/* -----------------------------------------------------------------------
 * compute_peak_to_peak
 * Formula: max(v) - min(v)
 * ----------------------------------------------------------------------- */
double compute_peak_to_peak(const WaveformSample *base, int n, size_t offset)
{
    double v_max = -DBL_MAX;
    double v_min =  DBL_MAX;
    const WaveformSample *ptr = base;

    for (int i = 0; i < n; i++, ptr++) {
        double v = get_voltage(ptr, offset);
        if (v > v_max) v_max = v;
        if (v < v_min) v_min = v;
    }

    return v_max - v_min;
}

/* -----------------------------------------------------------------------
 * compute_dc_offset
 * Formula: (1/N) * sum( v[i] )
 * For a balanced AC supply this should be ≈ 0 V.
 * ----------------------------------------------------------------------- */
double compute_dc_offset(const WaveformSample *base, int n, size_t offset)
{
    double sum = 0.0;
    const WaveformSample *ptr = base;

    for (int i = 0; i < n; i++, ptr++) {
        sum += get_voltage(ptr, offset);
    }

    return sum / (double)n;
}


double compute_std_dev(const WaveformSample *base, int n, size_t offset,
                       double dc_offset)
{
    double sum_sq_diff = 0.0;
    const WaveformSample *ptr = base;

    for (int i = 0; i < n; i++, ptr++) {
        double diff = get_voltage(ptr, offset) - dc_offset;
        sum_sq_diff += diff * diff;
    }

    return sqrt(sum_sq_diff / (double)n);
}


int count_clipped(const WaveformSample *base, int n, size_t offset)
{
    int count = 0;
    const WaveformSample *ptr = base;

    for (int i = 0; i < n; i++, ptr++) {
        double v = get_voltage(ptr, offset);
        /* fabs() from math.h gives the absolute value */
        if (fabs(v) >= CLIP_THRESHOLD) {
            count++;
        }
    }

    return count;
}


int check_compliance(double rms)
{
    return (rms >= V_MIN_COMPLIANT && rms <= V_MAX_COMPLIANT) ? 1 : 0;
}


uint8_t build_status_byte(int clipped_count, int compliant)
{
    uint8_t status = 0x00;

    if (clipped_count > 0) {
        status |= FLAG_CLIPPING;        /* OR sets bit 0 */
    }
    if (!compliant) {
        status |= FLAG_OUT_OF_RANGE;    /* OR sets bit 1 */
    }

    return status;
}


void run_analysis(const WaveformSample *samples, int n,
                  AnalysisResults *results)
{
    /* ------ Phase field offsets ------ */
    size_t off_A = offsetof(WaveformSample, phase_A_voltage);
    size_t off_B = offsetof(WaveformSample, phase_B_voltage);
    size_t off_C = offsetof(WaveformSample, phase_C_voltage);

    /* ------ DC offset (mean) — computed first; reused by std_dev ------ */
    results->dc_offset_A = compute_dc_offset(samples, n, off_A);
    results->dc_offset_B = compute_dc_offset(samples, n, off_B);
    results->dc_offset_C = compute_dc_offset(samples, n, off_C);

    /* ------ RMS voltage ------ */
    results->rms_A = compute_rms(samples, n, off_A);
    results->rms_B = compute_rms(samples, n, off_B);
    results->rms_C = compute_rms(samples, n, off_C);

    /* ------ Peak-to-peak amplitude ------ */
    results->peak_to_peak_A = compute_peak_to_peak(samples, n, off_A);
    results->peak_to_peak_B = compute_peak_to_peak(samples, n, off_B);
    results->peak_to_peak_C = compute_peak_to_peak(samples, n, off_C);

    /* ------ Standard deviation (merit extension) ------ */
    results->std_dev_A = compute_std_dev(samples, n, off_A, results->dc_offset_A);
    results->std_dev_B = compute_std_dev(samples, n, off_B, results->dc_offset_B);
    results->std_dev_C = compute_std_dev(samples, n, off_C, results->dc_offset_C);

    /* ------ Clipping count ------ */
    results->clipped_A = count_clipped(samples, n, off_A);
    results->clipped_B = count_clipped(samples, n, off_B);
    results->clipped_C = count_clipped(samples, n, off_C);

    /* ------ Tolerance compliance ------ */
    results->compliant_A = check_compliance(results->rms_A);
    results->compliant_B = check_compliance(results->rms_B);
    results->compliant_C = check_compliance(results->rms_C);

    /* ------ Bitwise status flags (merit extension) ------ */
    results->status_A = build_status_byte(results->clipped_A, results->compliant_A);
    results->status_B = build_status_byte(results->clipped_B, results->compliant_B);
    results->status_C = build_status_byte(results->clipped_C, results->compliant_C);

    /* ------ System-level averages (frequency, PF, THD) ------ */
    double freq_sum = 0.0, pf_sum = 0.0, thd_sum = 0.0;
    double freq_min =  DBL_MAX;
    double freq_max = -DBL_MAX;

    const WaveformSample *ptr = samples;
    for (int i = 0; i < n; i++, ptr++) {
        freq_sum += ptr->frequency;
        pf_sum   += ptr->power_factor;
        thd_sum  += ptr->thd_percent;

        if (ptr->frequency < freq_min) freq_min = ptr->frequency;
        if (ptr->frequency > freq_max) freq_max = ptr->frequency;
    }

    results->mean_frequency    = freq_sum / (double)n;
    results->mean_power_factor = pf_sum   / (double)n;
    results->mean_thd          = thd_sum  / (double)n;
    results->min_frequency     = freq_min;
    results->max_frequency     = freq_max;
}
