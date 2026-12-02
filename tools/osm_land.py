"""OSM multipolygon topology, preserving islands and holes without GIS dependencies."""


def land_code(tags):
    if tags.get('landuse') == 'forest' or tags.get('natural') in ('wood', 'scrub'):
        return 1
    if tags.get('natural') == 'water' or tags.get('water'):
        return 4
    if tags.get('landuse') in ('residential', 'industrial', 'commercial', 'farmyard'):
        return 2
    if tags.get('landuse') in ('farmland', 'meadow', 'grass', 'orchard', 'allotments'):
        return 0
    return None


def rings(parts):
    """Join unordered ways by node identity, including reversed segments."""
    pending = [list(p) for p in parts if len(p) > 1]
    result = []
    while pending:
        ring = pending.pop()
        while ring[0] != ring[-1]:
            for i, part in enumerate(pending):
                if part[0] == ring[-1]:
                    ring += part[1:]
                    break
                if part[-1] == ring[-1]:
                    ring += part[-2::-1]
                    break
                if part[-1] == ring[0]:
                    ring = part[:-1] + ring
                    break
                if part[0] == ring[0]:
                    ring = part[:0:-1] + ring
                    break
            else:
                raise ValueError('Unclosed OSM multipolygon ring')
            pending.pop(i)
        if len(ring) < 4:
            raise ValueError('Degenerate OSM multipolygon ring')
        result.append(ring)
    return result


def contains(ring, point):
    x, y = point
    inside = False
    for (ax, ay), (bx, by) in zip(ring, ring[1:]):
        if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
            inside = not inside
    return inside


def multipolygon(members, ways, nodes):
    groups = {'outer': [], 'inner': []}
    for member in members:
        role = member.get('role') or 'outer'
        if member.get('type') != 'way' or role not in groups:
            raise ValueError('Unsupported multipolygon member')
        groups[role].append(ways[member['ref']])

    def coordinates(role):
        return [[[nodes[n]['lon'], nodes[n]['lat']] for n in ring]
                for ring in rings(groups[role])]

    outer = coordinates('outer')
    inner = coordinates('inner')
    if not outer:
        raise ValueError('Missing outer ring')
    polygons = [[ring] for ring in outer]

    def area(polygon):
        return abs(sum(a[0] * b[1] - b[0] * a[1]
                       for a, b in zip(polygon[0], polygon[0][1:])))

    for hole in inner:
        candidates = [p for p in polygons if contains(p[0], hole[0])]
        if not candidates:
            raise ValueError('Hole outside OSM outer rings')
        # The smallest containing ring associates holes with the correct island.
        min(candidates, key=area).append(hole)
    return {'type': 'MultiPolygon', 'coordinates': polygons}
