#!/bin/sh
verstr="$1"

# Get the last field after '_V', add back 'V' if needed
verfield=$(echo "$verstr" | awk -F'_V' '{print $NF}')
case "$verfield" in
    V*) ;; # already has V
    *) verfield="V$verfield" ;;
esac

# Remove leading 'V'
verfield=${verfield#V}

#echo "Version field: $verfield"
# Split into major, minor, patch_p
major=$(echo "$verfield" | cut -d. -f1)
minor=$(echo "$verfield" | cut -d. -f2)
patch_p=$(echo "$verfield" | cut -d. -f3)

#echo "Parsed version: major=$major, minor=$minor, patch_p=$patch_p"
# Extract patch and P value
patch=$(echo "$patch_p" | cut -d_ -f1)
p=$(echo "$patch_p" | grep -oP '_P\K[0-9]+' || echo 0)

# Output the combined value
printf "%d\n" "$((major << 24 | minor << 16 | patch << 8 | p))"
