#include "game.c"
int main(void) { char why[128]; int ok = upnpOpen(27015, why, sizeof why); printf("upnp=%d why='%s' ext=%s cgnat(203.0.113.5)=%d\n", ok, why, upnpExtIP, upnpCgnat("203.0.113.5")); upnpClose(); return 0; }
