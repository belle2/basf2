#!/bin/bash

# List of radii to process
RADII=("17cm" "18cm" "19cm" "20cm" "21cm" "22cm" "23cm" "24cm" "25cm" \
       "26cm" "27cm" "28cm" "29cm" "30cm" "31cm" "32cm" "33cm" "34cm")

for R in "${RADII[@]}"; do
    echo "=========================================="
    echo "Running for R = $R"
    echo "=========================================="
    basf2 GenerateXmlFiles_FTL_multi_strip.py "$R"
done

echo "All done!"
