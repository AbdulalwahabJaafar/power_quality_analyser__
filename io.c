

#include "io.h"
#include "waveform.h"

#include <stdio.h>     
#include <stdlib.h>   
#include <string.h>    
#include <time.h>     

#define INITIAL_CAPACITY 128
#define GROWTH_FACTOR    2

/* -----------------------------------------------------------------------
 * load_csv
 * ----------------------------------------------------------------------- */
WaveformSample *load_csv(const char *filepath, int *count)
{
    *count = 0;

    /* --- Open file ---------------------------------------------------- */
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] Cannot open file: %s\n", filepath);
        fprintf(stderr, "        Check the path and try again.\n");
        return NULL;
    }

    /* --- Skip header row ---------------------------------------------- */
    char header_buf[512];
    if (fgets(header_buf, sizeof(header_buf), fp) == NULL) {
        fprintf(stderr, "[ERROR] File is empty or unreadable: %s\n", filepath);
        fclose(fp);
        return NULL;
    }
    /* header_buf now holds the column names line — we discard it */

    /* --- Allocate initial array --------------------------------------- */
    int capacity = INITIAL_CAPACITY;
    WaveformSample *samples = malloc((size_t)capacity * sizeof(WaveformSample));
    if (samples == NULL) {
        fprintf(stderr, "[ERROR] malloc failed during initial allocation.\n");
        fclose(fp);
        return NULL;
    }

    
    int rows_read = 0;
    WaveformSample row;

    while (fscanf(fp,
                  " %lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
                  &row.timestamp,
                  &row.phase_A_voltage,
                  &row.phase_B_voltage,
                  &row.phase_C_voltage,
                  &row.line_current,
                  &row.frequency,
                  &row.power_factor,
                  &row.thd_percent) == 8)
    {
        /* --- Grow buffer if needed ------------------------------------- */
        if (rows_read >= capacity) {
            capacity *= GROWTH_FACTOR;
            WaveformSample *tmp = realloc(samples,
                                          (size_t)capacity * sizeof(WaveformSample));
            if (tmp == NULL) {
                fprintf(stderr, "[ERROR] realloc failed at row %d.\n", rows_read);
                free(samples);
                fclose(fp);
                return NULL;
            }
            samples = tmp;
        }

        /* --- Write row into array using pointer arithmetic ------------ */
        *(samples + rows_read) = row;
        rows_read++;
    }

    fclose(fp);

    if (rows_read == 0) {
        fprintf(stderr, "[ERROR] No data rows found in: %s\n", filepath);
        free(samples);
        return NULL;
    }

    *count = rows_read;

    
    WaveformSample *final = realloc(samples, (size_t)rows_read * sizeof(WaveformSample));
    if (final == NULL) {
        /* Original block still valid — just return it */
        return samples;
    }

    return final;
}


int write_results(const char *output_path,
                  const AnalysisResults *results,
                  int n)
{
    FILE *fp = fopen(output_path, "w");
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] Cannot write to: %s\n", output_path);
        return -1;
    }

    /* Timestamp for the report header */
    time_t now = time(NULL);
    char *ts = ctime(&now);   /* ctime includes trailing newline */

    fprintf(fp, "================================================\n");
    fprintf(fp, "  POWER QUALITY WAVEFORM ANALYSIS REPORT\n");
    fprintf(fp, "  UGMFGT-15-1 — Programming for Engineers\n");
    fprintf(fp, "  Generated: %s", ts);
    fprintf(fp, "  Samples analysed: %d\n", n);
    fprintf(fp, "================================================\n\n");

    /* ------ Per-phase results ------ */
    const char *phases[3]      = { "A", "B", "C" };
    double rms[3]              = { results->rms_A, results->rms_B, results->rms_C };
    double ptp[3]              = { results->peak_to_peak_A, results->peak_to_peak_B, results->peak_to_peak_C };
    double dc[3]               = { results->dc_offset_A, results->dc_offset_B, results->dc_offset_C };
    double sd[3]               = { results->std_dev_A, results->std_dev_B, results->std_dev_C };
    int    clipped[3]          = { results->clipped_A, results->clipped_B, results->clipped_C };
    int    compliant[3]        = { results->compliant_A, results->compliant_B, results->compliant_C };
    uint8_t status[3]          = { results->status_A, results->status_B, results->status_C };

    for (int i = 0; i < 3; i++) {
        fprintf(fp, "--- Phase %s -------------------------------------------\n", phases[i]);
        fprintf(fp, "  RMS Voltage       : %8.4f V   [Nominal: 230 V]\n",      rms[i]);
        fprintf(fp, "  Tolerance (EN 50160): %s  (207–253 V)\n",
                compliant[i] ? "COMPLIANT    " : "NON-COMPLIANT");
        fprintf(fp, "  Peak-to-Peak      : %8.4f V\n",    ptp[i]);
        fprintf(fp, "  DC Offset         : %+.6f V\n",    dc[i]);
        fprintf(fp, "  Std Deviation     : %8.4f V\n",    sd[i]);
        fprintf(fp, "  Clipped Samples   : %d",           clipped[i]);
        if (clipped[i] > 0) {
            fprintf(fp, "  <-- WARNING: clipping detected (|V| >= %.1f V)", CLIP_THRESHOLD);
        }
        fprintf(fp, "\n");
        fprintf(fp, "  Status Byte       : 0x%02X  (bit0=clipping, bit1=out-of-range)\n",
                status[i]);
        fprintf(fp, "\n");
    }

    /* ------ System-wide metrics ------ */
    fprintf(fp, "--- System Metrics ------------------------------------\n");
    fprintf(fp, "  Frequency Range   : %.4f Hz to %.4f Hz  [Nominal: 50.0 Hz]\n",
            results->min_frequency, results->max_frequency);
    fprintf(fp, "  Mean Frequency    : %.6f Hz\n",  results->mean_frequency);
    fprintf(fp, "  Mean Power Factor : %.4f       [Ideal: 1.000]\n",
            results->mean_power_factor);
    fprintf(fp, "  Mean THD          : %.4f %%    [EN 50160 limit: 8%%]\n",
            results->mean_thd);
    fprintf(fp, "\n");

    /* ------ Summary ------ */
    int any_fault = (!results->compliant_A || !results->compliant_B || !results->compliant_C ||
                     results->clipped_A || results->clipped_B || results->clipped_C);

    fprintf(fp, "--- Summary -------------------------------------------\n");
    fprintf(fp, "  Overall status    : %s\n", any_fault ? "FAULTS DETECTED" : "ALL CLEAR");
    fprintf(fp, "  Phase A status    : 0x%02X — %s\n", results->status_A,
            results->status_A == 0 ? "Healthy" : "See flags above");
    fprintf(fp, "  Phase B status    : 0x%02X — %s\n", results->status_B,
            results->status_B == 0 ? "Healthy" : "See flags above");
    fprintf(fp, "  Phase C status    : 0x%02X — %s\n", results->status_C,
            results->status_C == 0 ? "Healthy" : "See flags above");
    fprintf(fp, "================================================\n");
    fprintf(fp, "  END OF REPORT\n");
    fprintf(fp, "================================================\n");

    fclose(fp);
    return 0;
}
