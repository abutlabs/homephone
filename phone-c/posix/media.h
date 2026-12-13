/* Call audio over peer-to-peer WebRTC, using libpeer (github.com/sepfy/libpeer),
 * a small C WebRTC stack that also runs on the ESP32. G.711 A-law, 8 kHz.
 *
 * The phone never trickles ICE: libpeer gathers its candidates before it
 * returns the SDP, and the browser waits for gathering to finish, so one
 * offer and one answer carry everything. */
#ifndef HP_MEDIA_H
#define HP_MEDIA_H

int media_init(const char *stun_url); /* stun_url may be NULL or "" */
void media_start(int offerer);
void media_remote(const char *sdp_type, const char *sdp);
void media_stop(void);

#endif
