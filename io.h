/*
 * io.h
 * Power Quality Waveform Analyser — UGMFGT-15-1
 *
 * Declares the two I/O functions:
 *   load_csv      — reads the CSV into a dynamically allocated array
 *   write_results — writes the plain-text report to results.txt
 */

#ifndef IO_H
#define IO_H

#include "waveform.h"   /* WaveformSample, AnalysisResults */

/* -----------------------------------------------------------------------
 * load_csv
 *
 * Opens the file at `filepath`, skips the header row, then reads every
 * data row into a dynamically allocated array of WaveformSample.
 *
 * Parameters:
 *   filepath — path to the CSV file (from argv[1])
 *   count    — output parameter; *count is set to the number of rows read
 *
 * Returns:
 *   Pointer to malloc'd WaveformSample array on success.
 *   NULL on any error (file not found, malloc failure, parse error).
 *   The caller is responsible for calling free() on the returned pointer.
 *
 * Error handling:
 *   If the file cannot be opened, an error message is printed to stderr
 *   and NULL is returned. The program in main.c checks for NULL and exits
 *   with EXIT_FAILURE — no silent failures.
 * ----------------------------------------------------------------------- */
WaveformSample *load_csv(const char *filepath, int *count);

/* -----------------------------------------------------------------------
 * write_results
 *
 * Writes a complete plain-text power quality report to `output_path`.
 * All metrics from the AnalysisResults struct are formatted and written.
 *
 * Parameters:
 *   output_path — destination filename (e.g. "results.txt")
 *   results     — pointer to the populated AnalysisResults struct
 *   n           — total number of samples analysed (for the header)
 *
 * Returns:
 *   0 on success, -1 on failure (file could not be opened for writing).
 * ----------------------------------------------------------------------- */
int write_results(const char *output_path,
                  const AnalysisResults *results,
                  int n);

#endif /* IO_H */
