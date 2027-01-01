import osmium
import math

MAP_FILE = "/Users/louisb/Documents/code/map_rendering/converter/map.osm"
CHUNK_SIZE=256


reader = osmium.io.Reader(MAP_FILE, osmium.osm.osm_entity_bits.NOTHING)
box = reader.header().box()
reader.close()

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


        coordinates = []

        for node in w.nodes:
            if node.location.valid():
                coordinates.append(latlong_to_xy(node.lat, node.lon))

        self.interesting_ways += 1
        self.int_ways.append({
            "id": w.id,
            "type": highway or waterway or building,
            "coords": coordinates,
        })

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

chunks = []

if box.valid():
    min_lon, min_lat = box.bottom_left.lon, box.bottom_left.lat
    max_lon, max_lat = box.top_right.lon, box.top_right.lat

    # Convert to your Web Mercator XY coordinates
    min_x, min_y = latlong_to_xy(min_lat, min_lon)
    max_x, max_y = latlong_to_xy(max_lat, max_lon)

    #all chunks start at multiples of 256 mercator metres
    left_boundary = math.ceil(min_x/CHUNK_SIZE) * CHUNK_SIZE
    top_boundary = math.ceil(max_y/CHUNK_SIZE) * CHUNK_SIZE
    bottom_boundary = math.ceil(min_y/CHUNK_SIZE) * CHUNK_SIZE
    right_boundary = math.ceil(max_x/CHUNK_SIZE) * CHUNK_SIZE

    x_chunks = (right_boundary - left_boundary)/CHUNK_SIZE
    y_chunks = (top_boundary - bottom_boundary)/CHUNK_SIZE

    print("Box is from", min_lon, min_lat, "to ", max_lon, max_lat, "aka ", min_x, min_y, max_x, max_y, "in web mercator units.")
    print("Area is ", x_chunks, "chunks wide and", y_chunks, "chunks tall, with a chunk size of", CHUNK_SIZE, "mercator metres")
    




print("\n--- SUMMARY ---")
print(f"Nodes: {inspector.nodes}")
print(f"Ways: {inspector.ways}")
print(f"Relations: {inspector.relations}")
print(f"Interesting ways: {inspector.interesting_ways}")

