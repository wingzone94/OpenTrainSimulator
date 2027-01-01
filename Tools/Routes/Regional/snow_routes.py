"""Timings, speed changes and passing loops for Hokuhoku and Oito.

Use chart distances, not km posts, in the emitted game data.  Published
endpoints and the estimated sections are documented in REVIEW_HOKUHOKU_OITO.
"""

def timetable(key, positions):
    # Seconds since departure. The evening Tokyo connections are not calls
    # on this route. Negative times leave a real station as a pass-through.
    if key == 'q2':
        return {'越後湯沢': (0, 0), '十日町': (1500, 1530), '直江津': (3420, 3420)}
    if key == 'q3':
        # 2020 revision, departure minutes at each of the four calls.
        return {'直江津': (0, 0), '虫川大杉': (875, 900), 'まつだい': (1475, 1500),
                '十日町': (2075, 2100), '六日町': (2735, 2760), '越後湯沢': (3660, 3660)}
    if key == 'q4':
        minutes = [('越後湯沢', 0), ('直江津', 47), ('魚津', 98),
                   ('富山', 112), ('高岡', 125), ('金沢', 150)]
    elif key == 'q5':
        minutes = [('金沢', 0), ('高岡', 26), ('富山', 40), ('魚津', 56),
                   ('糸魚川', 86), ('直江津', 111), ('越後湯沢', 164)]
    elif key == 'qc':
        minutes = [('松本', 0), ('豊科', 12), ('穂高', 17),
                   ('信濃大町', 35), ('白馬', 61), ('南小谷', 78)]
    elif key == 'qe':
        minutes = [('南小谷', 0), ('白馬', 15), ('信濃大町', 44),
                   ('穂高', 68), ('豊科', 75), ('松本', 90)]
    else:
        # All stations. A longer allowance on the non-electrified section
        # avoids trying to keep the 85 km/h electric-line schedule at 65.
        metres_per_sec, overhead = ((22., 49) if key in ('q0','q1') else
                                    (13., 65) if key in ('q8','q9') else (16., 42))
        result = {}
        elapsed = previous = 0
        for name, m in positions.items():
            arr = elapsed + (round((m-previous)/metres_per_sec) + overhead if m else 0)
            dep = arr + (25 if 0 < m < max(positions.values()) else 0)
            result[name] = arr, dep
            previous, elapsed = m, dep
        return result
    return {name: (60*t, 60*t + (60 if 0<t<minutes[-1][1] else 0)) for name,t in minutes}


def loop_sites(p):
    # Interpolate within the enclosing *station* interval, not across the
    # whole route. Joined paths have different lengths at both interfaces.
    def at(left, right, numerator, denominator):
        return round((p[left] + (p[right]-p[left])*numerator/denominator)/25)*25
    return [('赤倉信号場', at('魚沼丘陵','美佐島',49,86)),
            ('薬師峠信号場', at('十日町','まつだい',79,133)),
            ('儀明信号場', at('まつだい','ほくほく大島',49,94))]


def limits(key, p):
    if key in ('q6', 'q7', 'qc', 'qe'):
        east = [(p['松本'],95), (p['信濃大町'],85), (p['南小谷'],0)]
    elif key in ('q8', 'q9'):
        east = [(p['南小谷'],65), (p['中土'],85), (p['小滝'],65), (p['糸魚川'],0)]
    elif key in ('q0','q1'):
        # Current regular timetable, not the vehicle's design maximum.
        return [(0,95)]
    elif key in ('q2','q3'):
        east = [(p['越後湯沢'],100), (p['六日町'],110), (p['犀潟'],100), (p['直江津'],0)]
    else:
        # Historical Hakutaka. Separate two 140 km/h sections from the
        # 160 km/h main. The JR approaches and ramps are game estimates.
        sign = 1 if key=='q4' else -1
        east = [(p['越後湯沢'],110), (p['六日町'],130), (p['六日町']+sign*1400,160),
                (loop_sites(p)[1][1],140), (p['まつだい'],160), (p['虫川大杉'],140),
                (p['くびき'],160), (p['犀潟']-sign*1500,130), (p['犀潟'],110),
                (p['直江津'],130), (p['東富山'],120), (p['小杉'],130), (p['金沢'],0)]
    return sorted((min(a,b),v) for (a,v),(b,_) in zip(east,east[1:]))


def emit_route(emit,key,tag,positions):
    calls = timetable(key,positions)
    speeds = limits(key,positions)
    assert all(name in positions for name in calls)
    assert list(calls)==[name for name in positions if name in calls]
    assert positions[next(iter(calls))]==0 and positions[next(reversed(calls))]==max(positions.values())
    assert speeds[0][0]==0 and speeds[-1][0]<max(positions.values())
    assert all(a[0]<b[0] for a,b in zip(speeds,speeds[1:]))
    emit('SnowLimits','inline constexpr Band '+tag+'Limits[]={'+
         ','.join('{%d,%d}'%v for v in speeds)+'};')
    if key in ('q0','q1','q2','q3','q4','q5'):
        for name,centre in loop_sites(positions):
            emit('SnowLoops','{Route::%s,%d,%d,"%s"},'%(tag,centre,1 if key in ('q0','q2','q4') else -1,name))
    return calls
