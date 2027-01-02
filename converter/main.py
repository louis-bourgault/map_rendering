import osmium
import random
import math
import struct
import os

MAP_FILE = "/Users/louisb/Documents/code/map_rendering/converter/map.osm"
CHUNK_SIZE=256
CONVERTER_VERSION=1
OUTPUT_FILE = "/Users/louisb/Documents/code/map_rendering/output.map"

reader = osmium.io.Reader(MAP_FILE, osmium.osm.osm_entity_bits.NOTHING)
box = reader.header().box()
reader.close()
chunks = []
min_x = 0
min_y = 0
all_coords = []
left_boundary = 0
bottom_boundary = 0
x_chunks = 0
y_chunks = 0
num_chunks = 0

def latlong_to_xy(lat, long):
    #web mercator projects latlong into ground coordinates in metres.
    #these aren't real metres other than at the equator - these are distorted. In perth, the scale factr is aroun 1.18 so 256m = 217 real metres
    #at the furthest north major city in europe, Helsinki, it's 2 (60 degree latitude), which isnt great but not unusable
    r = 6_378_137.0 # approximate i think, idk how many decimal points we want. saved as a float
    return r * math.radians(long), r * math.log(math.tan((math.pi/4) + (math.radians(lat)/2)))

def get_chunk_index(x, y):
    if x_chunks <= 0 or y_chunks <= 0:
        return None
    xChunk = math.floor((x - left_boundary) / CHUNK_SIZE)
    yChunk = math.floor((top_boundary - y) / CHUNK_SIZE)
    if not (0 <= xChunk < x_chunks and 0 <= yChunk < y_chunks):
        return None
    return yChunk * x_chunks + xChunk

def merc_to_cm(merc, chunk_id=None):
    if chunk_id is None:
        chunk_x = math.floor((merc[0] - left_boundary) / CHUNK_SIZE)
        chunk_y = math.floor((top_boundary - merc[1]) / CHUNK_SIZE)
    else:
        chunk_y, chunk_x = divmod(chunk_id, x_chunks)
    chunk_origin_x = left_boundary + chunk_x * CHUNK_SIZE
    chunk_origin_y = top_boundary - chunk_y * CHUNK_SIZE

    local_x = merc[0] - chunk_origin_x
    local_y = chunk_origin_y - merc[1]

    clamped_x_cm = max(0, min(round(local_x * 100), CHUNK_SIZE * 100))
    clamped_y_cm = max(0, min(round(local_y * 100), CHUNK_SIZE * 100))
    return clamped_x_cm, clamped_y_cm

if box.valid():
    min_lon, min_lat = box.bottom_left.lon, box.bottom_left.lat
    max_lon, max_lat = box.top_right.lon, box.top_right.lat

    min_x, min_y = latlong_to_xy(min_lat, min_lon)
    max_x, max_y = latlong_to_xy(max_lat, max_lon)

    #all chunks start at multiples of 256 mercator metres
    left_boundary = math.ceil(min_x/CHUNK_SIZE) * CHUNK_SIZE
    top_boundary = math.ceil(max_y/CHUNK_SIZE) * CHUNK_SIZE
    bottom_boundary = math.ceil(min_y/CHUNK_SIZE) * CHUNK_SIZE
    right_boundary = math.ceil(max_x/CHUNK_SIZE) * CHUNK_SIZE

    x_chunks = (right_boundary - left_boundary)//CHUNK_SIZE
    y_chunks = (top_boundary - bottom_boundary)//CHUNK_SIZE # // means integer division
    num_chunks = x_chunks * y_chunks

    print("Box is from", min_lon, min_lat, "to ", max_lon, max_lat, "aka ", min_x, min_y, max_x, max_y, "in web mercator units.")
    print("Area is ", x_chunks, "chunks wide and", y_chunks, "chunks tall, with a chunk size of", CHUNK_SIZE, "mercator metres")


    for row in range(y_chunks - 1, -1, -1):
        chunk_y = bottom_boundary + row * CHUNK_SIZE
        for col in range(x_chunks):
            chunk = {
                "x": left_boundary + col * CHUNK_SIZE,
                "y": chunk_y,
                "features": [],
            }
            chunks.append(chunk)
else:
    print("theres a prob with bounding box")
    exit(1)

class OSMInspector(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.nodes = 0
        self.ways = 0
        self.relations = 0
        self.interesting_ways = 0
        self.coords = 0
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
        featureId = random.randint(0, (1 << 32) - 1)
        color = random.randbytes(2)

        currentChunkId = None
        segment_coords = []
        # self.int_ways.append({
        #     "id": w.id,
        #     "type": highway or waterway or building,
        #     "coords": coordinates,
        # })

        if len(coordinates) < 2:
            return



        def flush_segment(chunk_id, pts):
            if chunk_id is None or not (0 <= chunk_id < len(chunks)) or len(pts) < 2:
                return
            cm_pts = [merc_to_cm(pt, chunk_id) for pt in pts]
            deduped = [cm_pts[0]]
            for pt in cm_pts[1:]:
                if pt != deduped[-1]:
                    deduped.append(pt)
            if len(deduped) < 2:
                return
            start_idx = len(all_coords)
            all_coords.extend(deduped)
            self.coords = len(all_coords)
            chunks[chunk_id]["features"].append({
                "type": "W",
                "id": featureId,
                "start_or_x": start_idx,
                "len_or_y": len(deduped),
                "color": color,
            })

        for i, coord in enumerate(coordinates):
            thisChunkId = get_chunk_index(*coord)

            if i == 0:
                currentChunkId = thisChunkId
                segment_coords = [coord] if thisChunkId is not None else []
                continue

            prev_coord = coordinates[i - 1]
            prevChunkId = get_chunk_index(*prev_coord)

            if prevChunkId == thisChunkId:
                if thisChunkId is not None:
                    segment_coords.append(coord)
                currentChunkId = thisChunkId
                continue

            p0 = prev_coord
            p1 = coord
            dx = p1[0] - p0[0]
            dy = p1[1] - p0[1]

            ts = []

            if dx != 0.0:
                for gx_i in range(x_chunks + 1):
                    gx = left_boundary + gx_i * CHUNK_SIZE
                    if min(p0[0], p1[0]) <= gx <= max(p0[0], p1[0]):
                        t = (gx - p0[0]) / dx
                        if 0.0 < t < 1.0:
                            ts.append(t)

            if dy != 0.0:
                for gy_i in range(y_chunks + 1):
                    gy = bottom_boundary + gy_i * CHUNK_SIZE
                    if min(p0[1], p1[1]) <= gy <= max(p0[1], p1[1]):
                        t = (gy - p0[1]) / dy
                        if 0.0 < t < 1.0:
                            ts.append(t)

            ts = [0.0] + sorted(ts) + [1.0]
            ts = [t for k, t in enumerate(ts) if k == 0 or abs(t - ts[k - 1]) > 1e-6]

            chunk_slices = []
            min_nodes_per_chunk = 2

            for t_a, t_b in zip(ts[:-1], ts[1:]):
                t_mid = 0.5 * (t_a + t_b)
                mid_pt = (p0[0] + t_mid * dx, p0[1] + t_mid * dy)
                slice_chunk_id = get_chunk_index(*mid_pt)
                if slice_chunk_id is None:
                    continue

                slice_pts = [
                    (
                        p0[0] + (t_a + (s / (min_nodes_per_chunk - 1)) * (t_b - t_a)) * dx,
                        p0[1] + (t_a + (s / (min_nodes_per_chunk - 1)) * (t_b - t_a)) * dy,
                    )
                    for s in range(min_nodes_per_chunk)
                ]

                if chunk_slices and chunk_slices[-1][0] != slice_chunk_id:
                    border_pt = slice_pts[0]
                    if chunk_slices[-1][1][-1] != border_pt:
                        chunk_slices[-1][1].append(border_pt)

                chunk_slices.append([slice_chunk_id, slice_pts])

            if chunk_slices:
                first_chunk_id, first_pts = chunk_slices[0]
                if currentChunkId is not None and first_chunk_id == currentChunkId:
                    segment_coords.extend(first_pts[1:] if segment_coords else first_pts)
                    flush_segment(currentChunkId, segment_coords)
                    segment_coords = []
                    remaining_slices = chunk_slices[1:]
                else:
                    flush_segment(currentChunkId, segment_coords)
                    segment_coords = []
                    remaining_slices = chunk_slices

                for idx, (slice_chunk_id, slice_pts) in enumerate(remaining_slices):
                    is_last = idx == len(remaining_slices) - 1
                    if is_last:
                        currentChunkId = slice_chunk_id
                        segment_coords = list(slice_pts)
                    else:
                        flush_segment(slice_chunk_id, slice_pts)
                        
            else:
                flush_segment(currentChunkId, segment_coords)
                segment_coords = [coord] if thisChunkId is not None else []
                currentChunkId = thisChunkId

            # print(coord)

        flush_segment(currentChunkId, segment_coords)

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

for chunk in chunks:
    print(f"\nChunk at ({chunk['x']}, {chunk['y']}) has {len(chunk['features'])} features.")
    for feature in chunk['features']:
        print(f"  Feature type: {feature['type']}, start_or_x: {feature['start_or_x']}, len_or_y: {feature['len_or_y']}, color: {feature['color']}")
        coords = all_coords[feature['start_or_x']:feature['start_or_x'] + feature['len_or_y']]
        print(f"    Coordinates: {coords}")
    print("\n---\n")

#NOTES:
# so far, everything is in bottom left origin coordinates
# i want to make it top left

# --- FROM README ----
# File beginning for a download region: A fixed length header
# - version: uint32 - file version. i know this doesn't have to be a uint32, but it puts the struct up to a clean 32 bytes total
# - Top left x: int32 - mercator metres for all of these
# - Top left y: int32
# - Bottom right x: int32
# - Bottom right y: int32
# - chunks_offset: uint32
# - features_offset: uint32 - the offset from the beginning of the file that the lists of features begin, in bytes
# - points_offset: uint32 - offset from beginning of file for points list, in bytes

all_features = []
for chunk in chunks:
    chunk["features_offset"] = len(all_features)
    chunk["features_length"] = len(chunk["features"])
    all_features.extend(chunk["features"])

#manifest takes 32 bytes
#each chunk takes 12 bytes
#features take 16
#coords take 4

manifest_format = "<IiiiiIII" # little endian, uint32, int32, int32, int32, uint32, uint32, uint32
manifest_bytes = struct.pack(manifest_format, CONVERTER_VERSION, left_boundary, top_boundary, right_boundary, bottom_boundary, 32, 32 + len(chunks) * 16, 32 + len(chunks) * 16 + 16 * len(all_features))

with open(OUTPUT_FILE, "wb") as f:
    f.write(manifest_bytes)

    chunk_format = "<iiII" # little endian, int32, int32, uint32, uint32
    for chunk in chunks:
        chunk_bytes = struct.pack(chunk_format, chunk["x"], chunk["y"], chunk["features_offset"], chunk["features_length"])
        f.write(chunk_bytes)

    feature_format = "<IIIHBc" #little ending, uint32 (feature id), uint32 (start_or_x), uint32 (len_or_y), uint16 (color), uint8 (significance), type (character)

    for feature in all_features:
        if feature["type"] == "N":
            cm = merc_to_cm((feature["start_or_x"], feature["len_or_y"]))
            feature["start_or_x"] = cm[0]
            feature["len_or_y"] = cm[1]
            feature_bytes = struct.pack(feature_format, feature["id"], feature["start_or_x"], feature["len_or_y"], int.from_bytes(feature["color"], "little"), 0, feature["type"].encode("ascii"))
            f.write(feature_bytes)
            # we dont deal with single nodes yet, but it messes up the packing if we just dont include them
        else:
            feature_bytes = struct.pack(feature_format, feature["id"], feature["start_or_x"], feature["len_or_y"], int.from_bytes(feature["color"], "little"), 0, feature["type"].encode("ascii"))
            f.write(feature_bytes)

    for coord in all_coords:
        coord_bytes = struct.pack("<HH", *coord)
        f.write(coord_bytes)




print("\n--- SUMMARY ---")
print(f"Nodes: {inspector.nodes}")
print(f"Ways: {inspector.ways}")
print(f"Relations: {inspector.relations}")
print(f"Interesting ways: {inspector.interesting_ways}")