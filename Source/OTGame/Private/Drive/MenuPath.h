#pragma once
#include "DepartureBoard.h"

namespace ot::game {
// The next cursor step from the live screen to one train, for the scripted
// runs. They press the player's keys and never write a selection.
enum class MenuStep { There, Up, Down, Left, Right };
inline MenuStep menuStep(const DepartureBoard& b,int slot){
    using Pane=DepartureBoard::Pane;
    const auto toward=[](int from,int to,int n){
        const int ahead=((to-from)%n+n)%n;
        return ahead*2>n?MenuStep::Up:MenuStep::Down;
    };
    const int row=b.rowFor(slot);
    const auto want=DepartureBoard::routeOf(b.services[row]);
    if(b.line()!=want){
        if(b.pane!=Pane::Lines)return MenuStep::Left;
        const auto list=b.lines();
        return toward(b.lineRow(),DepartureBoard::place(list,want),int(list.size()));
    }
    if(b.pane!=Pane::Trains)return b.pane==Pane::Lines?MenuStep::Right:MenuStep::Left;
    const auto list=b.trains(want);
    return b.selection==row?MenuStep::There:toward(b.trainRow(),DepartureBoard::place(list,row),int(list.size()));
}
} // namespace ot::game
