#pragma once
enum Key { K_lampm, K_appmod, K_ct, K_gamma, K_asp, K_mute, K_menu, K_sourmenu, K_BC, K_vol, K_bri, K_con, K_sharp, K_ltim, K_tmp1, K_fan1, K_fan2, K_fan3, K_vkeystone, K_hkeystone, K_modelname, K_sysfwversion, K_scalerfwversion, K_mcufwversion, K_ballastfwversion, K_baud, K_pp, K_Highaltitude, K_led, K_error, K_up, K_down, K_left, K_right, K_enter, K_back, K_end };
inline constexpr unsigned field_count = K_up;
inline constexpr const char *names[] = {"lampm", "appmod", "ct", "gamma", "asp", "mute", "menu", "sourmenu", "BC", "vol", "bri", "con", "sharp", "ltim", "tmp1", "fan1", "fan2", "fan3", "vkeystone", "hkeystone", "modelname", "sysfwversion", "scalerfwversion", "mcufwversion", "ballastfwversion", "baud", "pp", "Highaltitude", "led", "error", "up", "down", "left", "right", "enter", "back"};
inline constexpr unsigned periods[] = {30000, 30000, 30000, 30000, 30000, 15000, 15000, 15000, 30000, 15000, 30000, 30000, 30000, 3600000, 60000, 60000, 60000, 60000, 60000, 60000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
inline bool allowed(Key k, const std::string &v) {
  switch(k) {
    case K_lampm: return v == "lnor" || v == "eco" || v == "seco";
    case K_appmod: return v == "bright" || v == "livingroom" || v == "filmmaker" || v == "sport" || v == "user1" || v == "isfday" || v == "isfnight" || v == "threed" || v == "hdr" || v == "hlg";
    case K_ct: return v == "normal" || v == "cool" || v == "warm" || v == "native";
    case K_gamma: return v == "1.8" || v == "2.0" || v == "2.1" || v == "2.2" || v == "2.3" || v == "2.4" || v == "2.5" || v == "2.6" || v == "BenQ";
    case K_asp: return v == "AUTO" || v == "16:9" || v == "4:3";
    case K_mute: return v == "on" || v == "off";
    case K_menu: return v == "on" || v == "off";
    case K_sourmenu: return v == "on" || v == "off";
    case K_BC: return v == "on" || v == "off";
    case K_vol: return v == "+" || v == "-" || in_range(v, 0, 20);
    case K_bri: return v == "+" || v == "-" || in_range(v, 0, 100);
    case K_con: return in_range(v, 0, 100);
    case K_sharp: return v == "+" || v == "-" || in_range(v, 0, 10);
    case K_vkeystone: return v == "+" || v == "-";
    case K_hkeystone: return v == "+" || v == "-";
    case K_up: return v == "";
    case K_down: return v == "";
    case K_left: return v == "";
    case K_right: return v == "";
    case K_enter: return v == "";
    case K_back: return v == "";
    default: return false;
  }
}
