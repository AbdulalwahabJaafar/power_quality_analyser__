/*
 * waveform.h
 * Power Quality Waveform Analyser — UGMFGT-15-1
 *
 * Defines the WaveformSample struct and declares all analysis functions.
 * Every row of the CSV is stored as one WaveformSample.
 */

#ifndef WAVEFORM_H
#define WAVEFORM_H

#include <stdint.h>   /* uint8_t for bitwise status flags */
#include <stddef.h>   /* size_t, offsetof                 */

/* -----------------------------------------------------------------------
 * Constants
 * ----------------------------------------------------------------------- */
#define NOMINAL_VOLTAGE   230.0   /* UK mains nominal RMS voltage (V)      */
#define TOLERANCE         0.10    /* EN 50160: ±10% deviation allowed       */
#define V_MIN_COMPLIANT  (NOMINAL_VOLTAGE * (1.0 - TOLERANCE))  /* 207 V   */
#define V_MAX_COMPLIANT  (NOMINAL_VOLTAGE * (1.0 + TOLERANCE))  /* 253 V   */
#define CLIP_THRESHOLD    324.9   /* Sensor hard limit — flag |V| >= this   */
#define NOMINAL_FREQ      50.0    /* UK mains frequency (Hz)                */

/* Bitwise phase status flags stored in a uint8_t                           */
#define FLAG_CLIPPING       (1U << 0)   /* bit 0 — phase has clipped samples */
#define FLAG_OUT_OF_RANGE   (1U << 1)   /* bit 1 — RMS outside tolerance      */

/* -----------------------------------------------------------------------
 * WaveformSample struct
 *
 * Mirrors one CSV row exactly. All 8 columns are stored as doubles.
 * The array of these structs is the central data structure of the program.
 * ----------------------------------------------------------------------- */
typedef struct {
    double timestamp;        /* seconds — sample time, 0.0002 s steps       */
    double phase_A_voltage;  /* V  — instantaneous Phase A voltage           */
    double phase_B_voltage;  /* V  — instantaneous Phase B voltage (−120°)   */
    double phase_C_voltage;  /* V  — instantaneous Phase C voltage (+120°)   */
    double line_current;     /* A  — line current magnitude                  */
    double frequency;        /* Hz — instantaneous frequency estimate        */
    double power_factor;     /* —  — ratio of real to apparent power (0–1)   */
    double thd_percent;      /* %  — Total Harmonic Distortion               */
} WaveformSample;

/* -----------------------------------------------------------------------
 * AnalysisResults struct
 *
 * Holds every computed metric for all three phases plus system averages.
 * Populated by run_analysis() and passed to write_results().
 * ----------------------------------------------------------------------- */
typedef struct {
    /* Per-phase metrics */
    double rms_A,         rms_B,         rms_C;
    double peak_to_peak_A, peak_to_peak_B, peak_to_peak_C;
    double dc_offset_A,  dc_offset_B,   dc_offset_C;
    double std_dev_A,    std_dev_B,      std_dev_C;
    int    clipped_A,    clipped_B,      clipped_C;
    int    compliant_A,  compliant_B,    compliant_C;

    /* Bitwise health flags — bit 0 clipping, bit 1 out of tolerance */
    uint8_t status_A, status_B, status_C;

    /* System-wide averages (read from CSV, not derived from voltage) */
    double mean_frequency;
    double mean_power_factor;
    double mean_thd;
    double min_frequency;
    double max_frequency;
} AnalysisResults;

/* -----------------------------------------------------------------------
 * Function declarations — implementations in waveform.c
 * ----------------------------------------------------------------------- */

/*
 * compute_rms
 * Returns the RMS voltage of one phase across n samples.
 * Pointer `base` points to the first WaveformSample; `offset` is the
 * byte offset within the struct to the chosen phase field.
 *
 * Using pointer arithmetic + a generic offset allows one function to
 * handle Phase A, B, and C without code duplication.
 */
double compute_rms(const WaveformSample *base, int n, size_t offset);

/*
 * compute_peak_to_peak
 * Returns max(v) − min(v) across all n samples for one phase.
 */
double compute_peak_to_peak(const WaveformSample *base, int n, size_t offset);

/*
 * compute_dc_offset
 * Returns the arithmetic mean of n samples for one phase.
 * For a clean AC signal this should be ≈ 0.00 V.
 */
double compute_dc_offset(const WaveformSample *base, int n, size_t offset);

/*
 * compute_std_dev
 * Returns the population standard deviation of one phase.
 * Requires two passes: first to find the mean, second to sum squared
 * deviations. This is a Merit/Distinction extension.
 */
double compute_std_dev(const WaveformSample *base, int n, size_t offset,
                       double dc_offset);

/*
 * count_clipped
 * Counts how many samples have |voltage| >= CLIP_THRESHOLD.
 * Returns the count as an int.
 */
int count_clipped(const WaveformSample *base, int n, size_t offset);

/*
 * check_compliance
 * Returns 1 (compliant) if V_MIN_COMPLIANT <= rms <= V_MAX_COMPLIANT,
 * 0 otherwise (non-compliant, must be flagged in the report).
 */
int check_compliance(double rms);

/*
 * build_status_byte
 * Encodes the health of one phase as a bitmask in a uint8_t.
 *   bit 0 (FLAG_CLIPPING)     — set if clipped_count > 0
 *   bit 1 (FLAG_OUT_OF_RANGE) — set if !compliant
 * Returns the populated byte.
 */
uint8_t build_status_byte(int clipped_count, int compliant);

/*
 * run_analysis
 * Master function — calls all per-phase helpers and populates every field
 * of the AnalysisResults struct. Called once from main.c.
 */
void run_analysis(const WaveformSample *samples, int n,
                  AnalysisResults *results);

#endif /* WAVEFORM_H */
