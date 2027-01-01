import osmium
import math

MAP_FILE = "/Users/louisb/Documents/code/map_rendering/converter/map.osm"

def latlong_to_xy(lat, long):
    #web mercator projects latlong into ground coordinates in metres.
    #these aren't real metres other than at the equator - these are distorted. In perth, the scale factr is aroun 1.18 so 256m = 217 real metres
    #at the furthest north major city in europe, Helsinki, it's 2 (60 degree latitude), which isnt great but not unusable
    r = 6_378_137.0 # approximate i think, idk how many decimal points we want. saved as a float
    return r * math.radians(long), r * math.log(math.tan((math.pi/4) + (math.radians(lat)/2)))

class OSMInspector(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.nodes = 0
        self.ways = 0
        self.relations = 0
        self.interesting_ways = 0
        self.int_ways = []

    def node(self, n):
        self.nodes += 1

    def way(self, w):
        self.ways += 1
        highway = w.tags.get("highway")
        waterway = w.tags.get("waterway")
        building = w.tags.get("building")

        if not (highway or waterway or building):
            return

        self.interesting_ways += 1
        self.int_ways.append(w)

        coordinates = []

        for node in w.nodes:
            if node.location.valid():
                coordinates.append(latlong_to_xy(node.lat, node.lon))

        if self.interesting_ways <= 15:
            print(f"\nWay ID: {w.id}")
            print(f"Highway: {highway}")
            print(f"Waterway: {waterway}")
            print(f"Building: {building}")
            print(f"Points: {len(coordinates)}")
            print(f"Tags: {dict((t.k, t.v) for t in w.tags)}")
            print(f"First coordinates: {coordinates[:3]}")

    def relation(self, r):
        self.relations += 1

inspector = OSMInspector()

inspector.apply_file(MAP_FILE, locations=True)



print("\n--- SUMMARY ---")
print(f"Nodes: {inspector.nodes}")
print(f"Ways: {inspector.ways}")
print(f"Relations: {inspector.relations}")
print(f"Interesting ways: {inspector.interesting_ways}")

