#pragma once
/* Numeric dotted versions with SemVer prerelease/build suffixes.
 * Other version strings use lexical comparison. */
int ota_version_compare(const char *a, const char *b);
