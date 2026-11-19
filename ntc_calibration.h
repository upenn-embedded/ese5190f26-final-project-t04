/* 
 * File:   ntc_calibration.h
 * Author: gaoqi
 *
 * Created on November 18, 2026, 6:40 PM
 */
#ifndef NTC_CALIBRATION_H
#define NTC_CALIBRATION_H

/* Nominal MF52 specifications from the project BOM. */
#define MF52_NOMINAL_R25_OHMS      10000u  /* At 25 C, +/-5%. */
#define MF52_NOMINAL_BETA_K        3950u
#define MF52_R25_REFERENCE_K       298.15f
#define NTC_NOMINAL_DIVIDER_OHMS   10000u

/* Record the upper 10 kOhm divider resistor, excluding the 1 kOhm ADC series resistor.
 * A measured value of 0 means pending. The effective value then uses the BOM nominal.
 * Offset = reference temperature - uncorrected NTC temperature, in signed 0.01 C units.
 * Leave the offset at 0 until both readings have stabilized and been recorded.
 */

/* PLATE probe (ADC0). */
#define PLATE_NTC_R25_OHMS               MF52_NOMINAL_R25_OHMS
#define PLATE_NTC_BETA_K                 MF52_NOMINAL_BETA_K
#define PLATE_NTC_DIVIDER_MEASURED_OHMS  0u
#define PLATE_NTC_OFFSET_CENTI_C         0
#define PLATE_NTC_DIVIDER_OHMS \
    (PLATE_NTC_DIVIDER_MEASURED_OHMS != 0u ? PLATE_NTC_DIVIDER_MEASURED_OHMS \
                                         : NTC_NOMINAL_DIVIDER_OHMS)

/* FIN probe (ADC1). */
#define FIN_NTC_R25_OHMS                 MF52_NOMINAL_R25_OHMS
#define FIN_NTC_BETA_K                   MF52_NOMINAL_BETA_K
#define FIN_NTC_DIVIDER_MEASURED_OHMS    0u
#define FIN_NTC_OFFSET_CENTI_C           0
#define FIN_NTC_DIVIDER_OHMS \
    (FIN_NTC_DIVIDER_MEASURED_OHMS != 0u ? FIN_NTC_DIVIDER_MEASURED_OHMS \
                                       : NTC_NOMINAL_DIVIDER_OHMS)

#endif /* NTC_CALIBRATION_H */


