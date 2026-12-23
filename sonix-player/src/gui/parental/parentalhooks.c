#include "parentalhooks.h"

#include "src/gui/audio/dacpage.h"
#include "src/gui/audio/eqpage.h"
#include "src/gui/audio/metronomepage.h"
#include "src/gui/audio/msebsettings.h"
#include "src/gui/audio/peqautoeq.h"
#include "src/gui/audio/peqpage.h"
#include "src/gui/audio/peqsettings.h"
#include "src/gui/bluetooth/airpodspage.h"
#include "src/gui/bluetooth/btaudio.h"
#include "src/gui/bluetooth/btreceiverpage.h"
#include "src/gui/bluetooth/btsettings.h"
#include "src/gui/ebook/ebookmarkspage.h"
#include "src/gui/ebook/ebookpage.h"
#include "src/gui/ebook/ebookreader.h"
#include "src/gui/ebook/ebooksettings.h"
#include "src/gui/flappybird/flappybird.h"
#include "src/gui/gearboy/gearboypage.h"
#include "src/gui/gearboy/gearboyplay.h"
#include "src/gui/gearboy/gearboysettings.h"
#include "src/gui/library/audiobooks.h"
#include "src/gui/library/browser.h"
#include "src/gui/library/filespage.h"
#include "src/gui/library/imageview.h"
#include "src/gui/library/textview.h"
#include "src/gui/nowplaying/chapters.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/settings/musicsettings.h"
#include "src/gui/shell/main_menu.h"
#include "src/gui/shell/morepage.h"
#include "src/gui/shell/quickpanel.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/topbar.h"
#include "src/gui/streaming/podcastcard.h"
#include "src/gui/streaming/podcastpage.h"
#include "src/gui/streaming/qobuzpage.h"
#include "src/gui/streaming/radiopage.h"
#include "src/gui/streaming/streaming.h"
#include "src/gui/streaming/tidalpage.h"
#include "src/gui/wireless/airplay.h"
#include "src/gui/wireless/dlna.h"
#include "src/gui/wireless/sonixlink.h"
#include "src/gui/wireless/wifisettings.h"
#include "src/gui/wireless/wifitransfer.h"
#include "src/gui/wireless/wireless.h"
#include "src/system/audio/alsa-controls.h"
#include "src/system/audio/metronome.h"
#include "src/system/audio/usbdac.h"
#include "src/system/bluetooth/bluetooth.h"
#include "src/system/bluetooth/btreceiver.h"
#include "src/system/gearboy/gearboy.h"
#include "src/system/net/wifi.h"
#include "src/system/net/wifitransfer.h"
#include "src/system/parental/parental.h"
#include "src/system/playback/device_state.h"
#include "src/system/streaming/podcastcache.h"
#include "src/system/streaming/podcastdl.h"
#include "src/system/streaming/qobuzcache.h"
#include "src/system/streaming/radio.h"
#include "src/system/streaming/tidalcache.h"

// ---------------------------------------------------------------------------
// The pages
//
// The way into every feature is closed where it is; this table is what stands
// behind that, for a route nobody thought of. A page that is private to its
// module is not in it: such a page is only opened from one that is, and the
// switcher forgets everything opened from a blocked page along with it.
// ---------------------------------------------------------------------------

static const struct {
	lv_obj_t **screen;
	parental_feature_t feature;
} PAGES[] = {
	{&gearboypage_screen, PARENTAL_GAMES},
	{&gearboyplay_screen, PARENTAL_GAMES},
	{&gearboysettings_screen, PARENTAL_GAMES},
	{&flappybird_screen, PARENTAL_GAMES},
	{&filespage_screen, PARENTAL_FILES},
	{&textview_screen, PARENTAL_FILES},
	{&imageview_screen, PARENTAL_FILES},
	{&audiobooks_screen, PARENTAL_AUDIOBOOKS},
	{&audiobooksettings_screen, PARENTAL_AUDIOBOOKS},
	{&audiobookcontrols_screen, PARENTAL_AUDIOBOOKS},
	{&audiobookscan_screen, PARENTAL_AUDIOBOOKS},
	{&chapters_screen, PARENTAL_AUDIOBOOKS},
	{&ebookpage_screen, PARENTAL_BOOKS},
	{&ebookreader_screen, PARENTAL_BOOKS},
	{&ebookmarkspage_screen, PARENTAL_BOOKS},
	{&ebookmarkbookpage_screen, PARENTAL_BOOKS},
	{&ebooksettings_screen, PARENTAL_BOOKS},
	{&btsettings_screen, PARENTAL_BLUETOOTH},
	{&btaudio_screen, PARENTAL_BLUETOOTH},
	{&btreceiverpage_screen, PARENTAL_BLUETOOTH},
	{&airpodspage_screen, PARENTAL_BLUETOOTH},
	{&dacpage_screen, PARENTAL_DAC},
	{&metronomepage_screen, PARENTAL_METRONOME},
	{&wifisettings_screen, PARENTAL_WIFI},
	{&airplay_screen, PARENTAL_WIFI},
	{&dlna_screen, PARENTAL_WIFI},
	{&wifitransfer_screen, PARENTAL_WIFI},
	{&streaming_screen, PARENTAL_STREAMING},
	{&tidal_screen, PARENTAL_STREAMING},
	{&tidal_list_screen, PARENTAL_STREAMING},
	{&qobuz_screen, PARENTAL_STREAMING},
	{&qobuz_list_screen, PARENTAL_STREAMING},
	{&radiopage_screen, PARENTAL_STREAMING},
	{&radiolist_screen, PARENTAL_STREAMING},
	{&radiosearch_screen, PARENTAL_STREAMING},
	{&podcast_screen, PARENTAL_STREAMING},
	{&podcast_list_screen, PARENTAL_STREAMING},
	{&podcastcard_screen, PARENTAL_STREAMING},
	{&podcastcard_feed_screen, PARENTAL_STREAMING},
};

// The same for the pages that are handed out by a function.
static const struct {
	lv_obj_t *(*screen)(void);
	parental_feature_t feature;
} MADE_PAGES[] = {
	{eqpage_screen, PARENTAL_SOUND_EFFECTS}, {peqpage_screen, PARENTAL_SOUND_EFFECTS}, {peqsettings_screen, PARENTAL_SOUND_EFFECTS}, {peqautoeq_screen, PARENTAL_SOUND_EFFECTS}, {musicsettings_mseb_screen, PARENTAL_SOUND_EFFECTS}, {msebsettings_screen, PARENTAL_SOUND_EFFECTS},
};

bool parentalhooks_screen_allowed(lv_obj_t *screen) {
	if (!screen) {
		return true;
	}
	if (screen == morepage_screen) {
		return morepage_has_tiles();
	}
	if (screen == wireless_screen || screen == sonixlink_screen) {
		return wireless_has_tiles();
	}
	for (size_t i = 0; i < sizeof(PAGES) / sizeof(PAGES[0]); i++) {
		if (*PAGES[i].screen == screen) {
			return parental_allowed(PAGES[i].feature);
		}
	}
	for (size_t i = 0; i < sizeof(MADE_PAGES) / sizeof(MADE_PAGES[0]); i++) {
		if (MADE_PAGES[i].screen() == screen) {
			return parental_allowed(MADE_PAGES[i].feature);
		}
	}
	return true;
}

// ---------------------------------------------------------------------------
// The change
// ---------------------------------------------------------------------------

// What is allowed, one bit each, and whether controls are on at all.
static unsigned allowed_now(void) {
	unsigned bits = parental_active() ? 1u << PARENTAL_FEATURE_COUNT : 0;
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		if (parental_allowed((parental_feature_t)i)) {
			bits |= 1u << i;
		}
	}
	return bits;
}

static void stop_blocked(void) {
	if (!parental_allowed(PARENTAL_GAMES)) {
		// Its page stops it on the way out, except towards the game's settings,
		// where it waits paused.
		gearboy_stop();
	}
	if (!parental_allowed(PARENTAL_METRONOME)) {
		metronome_stop();
	}
	if (!parental_allowed(PARENTAL_DAC)) {
		usbdac_state_t dac;
		usbdac_get_state(&dac);
		if (dac.active || dac.starting) {
			usbdac_stop();
		}
	}
	if (!parental_allowed(PARENTAL_BLUETOOTH)) {
		btreceiver_stop();
	}
	if (!parental_allowed(PARENTAL_WIFI) && wifitransfer_get_enabled()) {
		wifitransfer_set_enabled(false);
	}
	if (!parental_allowed(PARENTAL_STREAMING)) {
		podcastdl_cancel();
		podcastcache_abandon_all();
		qobuzcache_abandon_all();
		tidalcache_abandon_all();
	}
	if (device_state_parental_changed()) {
		if (player_sheet_is_open()) {
			player_sheet_close(false);
		}
		player_refresh_now_playing();
	}
}

static void changed_cb(void) {
	static unsigned last;
	static bool known;

	// First, and on every step of the parent's slider: the level goes down
	// with it.
	volume_parental_changed();
	topbar_refresh_volume(get_volume_percent());

	// The rest only when something was given or taken.
	unsigned now = allowed_now();
	if (known && now == last) {
		return;
	}
	known = true;
	last = now;

	// The page before what runs on it: leaving is what lets go of a game's
	// picture and of the keys.
	switcher_drop_blocked();
	stop_blocked();
	bluetooth_parental_changed();
	wifi_parental_changed();
	topbar_refresh_radios();

	main_menu_refresh();
	morepage_refresh();
	wireless_refresh();
	browser_refresh(); // the audiobook and podcast folders come and go
	quickpanel_parental_changed();
	musicsettings_parental_changed();
}

void parentalhooks_init(void) { parental_on_change(changed_cb); }
