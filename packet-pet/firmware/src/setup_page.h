// ============================================================================
//  setup_page.h - Packet Pet's WiFi setup page. The list of networks on it is
//  in shared/setup_list.h, because Pocket Pet has the same one.
// ============================================================================
#pragma once
#include "setup_list.h"

namespace setup_page {
static const char PAGE[] = R"html(<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Packet Pet</title>
)html" SETUP_STYLE R"html(<h1>Packet Pet</h1>
<p>Your own WiFi, for Guard and Checkup. The password is saved encrypted. Someone who gets hold of the pet itself could still work it out, so a guest or lab network is the better choice.</p>
<form method=post action=/save>
)html" SETUP_PICK R"html(<label for=push>Phone alerts (optional)</label><input id=push name=push maxlength=150 placeholder='https://ntfy.sh/a-long-secret-topic'>
<p>Anyone who knows that address can read the alerts. They hold the alert's name and details, such as a network name or a device address, never a password.</p>
<input type=hidden name=zone id=zone>
<button class=go>Save</button>
</form>
)html" SETUP_SCRIPT R"html($('zone').value = -new Date().getTimezoneOffset();
)html" SETUP_LIST;
}  // namespace setup_page
