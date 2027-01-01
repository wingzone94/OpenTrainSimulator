"""Former Hokuriku Line, full-length fictional through workings on today's infrastructure."""

ROUTES = ('zw','zx','zy','zz')
EXPRESS = '米原 長浜 敦賀 武生 鯖江 福井 芦原温泉 加賀温泉 小松 金沢 高岡 富山 魚津 糸魚川 直江津'.split()
SHIKIBU_ID = 'rc4_zw_shikibu'


def with_shikibu(stops, d):
    # The N02-25 source predates this station. Preserve all vertex indices,
    # centreline geometry and the lengths of both neighbouring approaches.
    if any(n=='しきぶ' for _,n in stops):
        return stops,d
    result = list(stops)
    for at, ((i,a),(j,b)) in enumerate(zip(stops,stops[1:])):
        if {a,b} != {'王子保','武生'}:
            continue
        oshio,takefu = (d[i],d[j]) if a=='王子保' else (d[j],d[i])
        # Hapi.h local chart has 2.5 km and 1.8 km. Fit to this chart's
        # 25-metre samples rather than shifting all downstream station IDs.
        metres = round((oshio+(takefu-oshio)*25/43)/25)*25
        assert d[i] < metres < d[j]
        result.insert(at+1,('shikibu','しきぶ'))
        distances = dict(enumerate(d))
        distances[-1] = d[-1]
        distances['shikibu'] = metres
        return result,distances
    raise ValueError('Missing Oshio–Takefu link')


def power(section, a, b, p):
    if {a,b} in ({'敦賀','南今庄'},{'えちご押上ひすい海岸','梶屋敷'}):
        return 'DC1500_to_AC20000_60Hz' if a in ('敦賀','梶屋敷') else 'AC20000_60Hz_to_DC1500'
    if section=='ha':
        return 'DC1500'
    if section=='he':
        if abs(p[a]-p['直江津'])<=abs(p['梶屋敷']-p['直江津']):
            return 'DC1500'
    return 'AC20000_60Hz'


def zone(a,b):
    pair = {a,b}
    if pair & {'福井','金沢','富山','高岡','直江津'}:
        return 'se_urban'
    if pair & {'近江塩津','新疋田','南今庄','牛ノ谷','倶利伽羅','親不知','筒石','名立'}:
        return 'se_hills'
    if pair & {'長浜','敦賀','武生','鯖江','小松','松任','魚津','糸魚川'}:
        return 'sk_suburb'
    return 'se_rural'


def emit_route(emit,key,tag,p):
    assert key in ROUTES
    # Route ceilings. Vehicle-specific top speeds are capped separately.
    express = key in ('zy','zz')
    east = [('米原',120),('近江塩津',130),('小杉',120),('東富山',130),('直江津',0)]
    limits = sorted((min(p[a],p[b]),v) for (a,v),(b,_) in zip(east,east[1:]))
    if not express:
        limits = [(0,120)]
    assert limits[0][0]==0 and all(a[0]<b[0] for a,b in zip(limits,limits[1:]))
    emit('CoastLimits','inline constexpr Band '+tag+'Limits[]={'+
         ','.join('{%d,%d}'%v for v in limits)+'};')
    stops = {}
    previous = elapsed = 0
    for name,m in p.items():
        if express and name not in EXPRESS:
            continue
        # Fictional timing, with allowance for the slowest shared stock.
        arr = elapsed + (round((m-previous)/(27 if express else 22)) + (68 if express else 54) if m else 0)
        wait = 90 if name in ('敦賀','福井','金沢','富山','糸魚川') else 45 if express else 30
        dep = arr + (wait if 0<m<max(p.values()) else 0)
        stops[name] = arr,dep
        previous,elapsed = m,dep
    expected = EXPRESS if key=='zy' else EXPRESS[::-1] if key=='zz' else list(p)
    assert list(stops)==expected
    return stops
