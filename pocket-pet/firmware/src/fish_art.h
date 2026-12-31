// fish_art.h - the fish, 16 x 10. k = outline, b = body, l = belly, a = fins and marks, w = white of the eye. Used by both builds.
#pragma once
#include "solo_games.h"

static const char* const FISH_ART[solo::FISH + 1][10] = {
{"................","................","................","kk....kkkkkk....","kak.kkbbbbbbkk..",".kakbbbbbbbwkbk.",".kakllllllllllk.","kak.kkllllllkk..","kk....kkkkkk....","................"},
{"......kkkk......",".....kaaaak.....","kk..kkkkkkkkk...","kakkbbbbbbbbbk..","kaabbabbabbwkbk.",".kabbbabbabbbbk.","kaabbabbabbbbbk.","kakkllllllllkk..","kk..kkkaakkk....",".......kk......."},
{"......kkkkk.....",".....kaaaaak....","kk..kkkkkkkkk...","kakkbbabbabbbkk.",".kabbbabbabbwkbk",".kabbbabbabbbbbk","kakkllllllllkkk.","kk..kkkkkkkkk...",".......kak......","........k......."},
{"....k..k..k.....",".....kkkkkk.k...","..k.kbbbbbbk....","kk.kbbabbabbk.k.","kakbbbbbbbbwkk..","kakbbbbbbbbbbk..","kk.kllllllllk.k.","..k.kllllllk....",".....kkkkkk.k...","....k..k..k....."},
{".....kkkkkk.....","....kaaaaaak....","kk.kbbbbbbbbk...","kakbbbbbbbbbbk..",".kabbbbbbbbwkbk.",".kabbbbbbbbbbbk.","kakbbbbbbbbbak..","kk.kllllllllk...","....kaaaaaak....",".....kkkkkk....."},
{"................",".....kkkk.......","kk...kaakkkkk...","kak.kkbbbbbbbkk.",".kakbbbbbbbbwkbk",".kabbbbbbbbbbbbk","kakkllllllllkkk.","kk..kkkkkkkkk.k.","........kak.k..k","........kk.k...."},
{"................","..kkkk....kkkk..",".kbbbbkkkkbbwkk.",".kbkkbbbbbbbbbbk",".kbkkllllllkkkk.",".kbk.kkkkkk.....",".kabkkkkk.......","..kabbbbbk......","...kkkkkak......","........kk......"},
{".......kkkk.....","......kaaaak....","kk..kkkkkkkkkk..","kakkbbbbalbbbbk.",".kabbalbbbbbwkbk",".kabbbbbbalbbbbk","kakkllllllllllk.","kk..kkkkkkkkkk..","......kaaaak....",".......kkkk....."},
{"................",".....kkkkkk.....",".....kaaaak.....",".....kbbbbk.....",".....kbbbbk.....",".....kbbbbbkkk..",".....kbbbbbbbbk.",".....kllllllllk.",".....kkkkkkkkkk.","................"}};
