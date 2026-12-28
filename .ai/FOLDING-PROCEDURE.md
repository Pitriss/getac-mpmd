# Getac V110-G3: Physical Tablet Conversion

Source: Getac V110-G3 User Manual, "Operating in Tablet Mode", pages 5-6.
Reference: https://fccid.io/m/452e9a06ee70b6139ca84eba981b9d6b1f8fb7d733371cb1358c5b24e221df73.pdf

## Documented mechanical procedure

1. Open the display until it is almost perpendicular to the keyboard/base.
2. Rotate the display counter-clockwise by 180 degrees around its display pivot.
   Do not rotate clockwise or beyond 180 degrees.
3. Fold the display down onto the computer, with the display facing outward/up.
4. Engage the cover latch and clamp. Verify that both guide pins are correctly seated.

## Two distinct mechanical motions

- Opening/folding changes the angle between the display assembly and keyboard/base.
- Display rotation turns the display assembly by 180 degrees around its pivot.

A lid opened to 180 degrees is NOT, by itself, the documented tablet configuration.

## Classifier scope

Recognize only the final physical endpoint:

- ACPI lid closed: CLOSED_LAPTOP, once verified against the actual hardware state.
- ACPI lid open and display folded flat in the documented tablet configuration: TABLET.
- ACPI lid open and any other physical configuration: LAPTOP.
- Missing or invalid required signals: UNAVAILABLE.

No movement tracking, hinge-path tracking, intermediate posture classification,
screen-rotation tracking, or display-orientation input.

The 180-degree display rotation is part of the mechanical conversion procedure.
It is NOT a classifier input.

## Correction to previous sensor investigation

The earlier test labelled "lid open 180-degree position" must not be treated as
tablet mode. It did not establish the documented tablet endpoint unless the
display had also been rotated around its pivot and folded down display-facing-outward.

Previously collected measurements remain valid for the exact physical positions
captured. Their labels must not be generalized to the documented tablet endpoint.

Verify the ACPI lid-switch state in the actual folded tablet configuration before
relying on the proposed lid-switch truth table.

## Hardware safety

Do not force the display beyond the documented rotation limit.
Do not engage the latch unless both guide pins are correctly seated.
