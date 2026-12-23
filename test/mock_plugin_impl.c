// #include "ocpn_plugin.h"

typedef struct wxMenuItem wxMenuItem;
typedef struct opencpn_plugin opencpn_plugin;

// OpenCPN implements these two by forwarding to its georef functions, which
// the plugin has its own copy of (src/georef.cpp). Do the same, so headless
// code (route statistics, route simplification, the e2e runner) gets real
// distances.
double DistGreatCircle(double slat, double slon, double dlat, double dlon);
void DistanceBearingMercator(double lat1, double lon1, double lat0,
                             double lon0, double *brg, double *dist);

double DistGreatCircle_Plugin(double slat, double slon, double dlat,
                              double dlon) {
  return DistGreatCircle(slat, slon, dlat, dlon);
}

int AddCanvasContextMenuItem(wxMenuItem *pitem, opencpn_plugin *pplugin) { return 1; }
int AddCanvasMenuItem(wxMenuItem *pitem, opencpn_plugin *pplugin, const char *name) { return 0; }
// void DimeWindow(wxWindow *win) {}
void DistanceBearingMercator_Plugin(double lat0, double lon0, double lat1,
                                    double lon1, double *brg, double *dist) {
  DistanceBearingMercator(lat0, lon0, lat1, lon1, brg, dist);
}

