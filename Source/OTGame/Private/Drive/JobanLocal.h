#pragma once
namespace ot::game::joban {
struct Local { double centre; const char* name; int index; int after; };
inline constexpr Local stations[]={
 {9900.,"綾瀬",18,4},{12100.,"亀有",19,4},{14000.,"金町",20,4},
 {19900.,"北松戸",22,5},{21200.,"馬橋",23,5},{22800.,"新松戸",24,5},
 {24100.,"北小金",25,5},{26600.,"南柏",26,5},{31300.,"北柏",28,6}};
}
