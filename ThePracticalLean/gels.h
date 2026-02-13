#ifndef GELS_H
#define GELS_H

// ═══════════════════════════════════════════════════════════════
// THE PRACTICAL — Gel Lookup Table
// ═══════════════════════════════════════════════════════════════
// Maps colour temperatures to the nearest common gel equivalent.
// A gaffer will see "Full CTO" and know exactly what that means.

struct GelEntry {
  uint16_t cctCenter;   // Approximate CCT this gel produces
  const char* name;     // Common name
  const char* code;     // Lee filter code (or "—" for standard points)
};

const GelEntry GEL_TABLE[] = {
  { 1800, "Deep Amber",    "Lee 135" },
  { 2000, "Deep CTO",      "Lee 158" },
  { 2500, "Full CTO+",     "Lee 204+" },
  { 2900, "Full CTO",      "Lee 204" },
  { 3050, "3/4 CTO",       "Lee 285" },
  { 3200, "Tungsten",      "—"       },
  { 3400, "3/4 CTO inv",   "Lee 285" },
  { 3800, "1/2 CTO",       "Lee 205" },
  { 4100, "3/8 CTO",       "Lee 444" },
  { 4300, "1/4 CTO",       "Lee 206" },
  { 4500, "1/8 CTO",       "Lee 223" },
  { 4800, "Warm Daylight",  "—"       },
  { 5200, "Cool Daylight",  "—"       },
  { 5600, "Daylight",      "—"       },
  { 5900, "1/8 CTB",       "Lee 218" },
  { 6100, "1/4 CTB",       "Lee 203" },
  { 6300, "1/2 CTB",       "Lee 202" },
  { 6500, "Full CTB",      "Lee 201" },
};

const int GEL_TABLE_SIZE = sizeof(GEL_TABLE) / sizeof(GEL_TABLE[0]);

// Find the nearest gel entry for a given CCT
inline const GelEntry& findNearestGel(uint16_t cct) {
  int bestIdx = 0;
  int bestDist = abs((int)cct - (int)GEL_TABLE[0].cctCenter);

  for (int i = 1; i < GEL_TABLE_SIZE; i++) {
    int dist = abs((int)cct - (int)GEL_TABLE[i].cctCenter);
    if (dist < bestDist) {
      bestDist = dist;
      bestIdx = i;
    }
  }
  return GEL_TABLE[bestIdx];
}

#endif
