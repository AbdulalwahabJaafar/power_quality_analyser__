

#include <stdio.h>     
#include <stdlib.h>   

#include "waveform.h"  
#include "io.h"        
/* Output report filename — could be made a second CLI argument if needed */
#define RESULTS_FILE "results.txt"


static void print_results(const AnalysisResults *r, int n)
{
    printf("\n");
    printf("================================================\n");
    printf("  POWER QUALITY WAVEFORM ANALYSIS REPORT\n");
    printf("  Samples analysed: %d\n", n);
    printf("================================================\n\n");

    /* Helper arrays for compact loop-based printing */
    const char *labels[3] = { "A", "B", "C" };

    double rms[3]     = { r->rms_A,          r->rms_B,          r->rms_C          };
    double ptp[3]     = { r->peak_to_peak_A,  r->peak_to_peak_B,  r->peak_to_peak_C  };
    double dc[3]      = { r->dc_offset_A,     r->dc_offset_B,     r->dc_offset_C     };
    double sd[3]      = { r->std_dev_A,       r->std_dev_B,       r->std_dev_C       };
    int clip[3]       = { r->clipped_A,       r->clipped_B,       r->clipped_C       };
    int ok[3]         = { r->compliant_A,     r->compliant_B,     r->compliant_C     };
    unsigned status[3]= { r->status_A,        r->status_B,        r->status_C        };

    for (int i = 0; i < 3; i++) {
        printf("--- Phase %s -------------------------------------------\n", labels[i]);
        printf("  RMS Voltage        : %.4f V\n",      rms[i]);
        printf("  EN 50160 Tolerance : %s\n",
               ok[i] ? "COMPLIANT (207-253 V)" : "NON-COMPLIANT *** ALERT ***");
        printf("  Peak-to-Peak       : %.4f V\n",      ptp[i]);
        printf("  DC Offset          : %+.6f V\n",     dc[i]);
        printf("  Std Deviation      : %.4f V\n",      sd[i]);
        printf("  Clipped Samples    : %d%s\n",        clip[i],
               clip[i] > 0 ? "  <-- WARNING" : "");
        printf("  Status Byte        : 0x%02X\n",      status[i]);
        printf("\n");
    }

    printf("--- System Metrics ------------------------------------\n");
    printf("  Frequency Range    : %.4f to %.4f Hz\n",
           r->min_frequency, r->max_frequency);
    printf("  Mean Frequency     : %.6f Hz\n", r->mean_frequency);
    printf("  Mean Power Factor  : %.4f\n",    r->mean_power_factor);
    printf("  Mean THD           : %.4f %%\n", r->mean_thd);
    printf("\n");

    int any_fault = (!r->compliant_A || !r->compliant_B || !r->compliant_C ||
                     r->clipped_A || r->clipped_B || r->clipped_C);
    printf("--- Overall Status ------------------------------------\n");
    printf("  %s\n", any_fault ? "FAULTS DETECTED - see phase details above"
                                : "ALL CLEAR - supply within normal parameters");
    printf("================================================\n\n");
}

/* -----------------------------------------------------------------------
 * main
 * ----------------------------------------------------------------------- */
int main(int argc, char *argv[])
{
    /* --- Validate arguments ------------------------------------------- */
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <path_to_csv>\n", argv[0]);
        fprintf(stderr, "Example: %s power_quality_log.csv\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *csv_path = argv[1];  

    /* --- Load CSV ------------------------------------------------------ */
    printf("[INFO] Loading data from: %s\n", csv_path);

    int sample_count = 0;
    
    WaveformSample *samples = load_csv(csv_path, &sample_count);
    if (samples == NULL) {
        /* Error message already printed by load_csv() */
        return EXIT_FAILURE;
    }

    printf("[INFO] Loaded %d samples successfully.\n", sample_count);

    /* --- Run analysis -------------------------------------------------- */
    AnalysisResults results;  /* stack-allocated; no malloc needed here    */
    run_analysis(samples, sample_count, &results);

    /* --- Display results ----------------------------------------------- */
    print_results(&results, sample_count);

    /* --- Write report file --------------------------------------------- */
    printf("[INFO] Writing report to: %s\n", RESULTS_FILE);
    if (write_results(RESULTS_FILE, &results, sample_count) != 0) {
        fprintf(stderr, "[WARNING] Could not write results file.\n");
        /* Not fatal — analysis is complete; just warn and continue */
    } else {
        printf("[INFO] Report written successfully.\n");
    }

    free(samples);
    samples = NULL;

    return EXIT_SUCCESS;
}
