# Map Rendering


`cmake -S . -B build`

`cmake --build build`

`./build/map_rendering`


# Data Model
### Header
File beginning for a download region: A fixed length header
- version: uint32 - file version. i know this doesn't have to be a uint32, but it puts the struct up to a clean 32 bytes total
- Top left x: int32
- Top left y: int32
- Bottom right x: int32
- Bottom right y: int32
- chunks_offset: uint32
- features_offset: uint32 - the offset from the beginning of the file that the lists of features begin, in bytes
- points_offset: uint32 - offset from beginning of file for points list, in bytes


Data is split into chunks, each of them (for now) 256x256 metres (mercator web scaling, not actual ground metres - the ground distance is shorter closer to the poles).
Chunk boundaries MUST be on multiples of 256 metres. Any data that doesn't cleanly fit in these boxes will be discarded; therefore, when downloading your OSM section, always aim to get a good 256 metres to the sides of whatever you want included to make sure its included.
Chunks are ordered from top left to bottom right, so if you don't want to, you don't absolutely need to check the chunk bounds before rendering
Each chunk stores:

- its top left coordinates, in mercator metres. 
- a list of features. In the python representation, this is simply a list. However, with the actual byte storage it will instead be an offset and a length of where the features are

- x: int32 (signed) - 4 bytes
- y: int32 (signed) - 4 bytes
- features_offset: uint32 - offset in number of features from the beginning of the feature set - 4 bytes
- features_length: uint32 - number of features in this chunk - 4 bytes

Total: 16 bytes

A feature is either a complete feature, or a chunk segment of one. It contains

- Feature_id (uint32) - 
- offset/x (uint32) (if this is a node, this data will encode its x position, in centimetres, from the top left of the chunk it is within. If it's a way or polygon, this will be a file offset to where the list of points for this starts)
  - POINT INDEX, not a byte offset
- length/y (uint32) ditto above; if node, the y position in cm from chunk boundary. If way, this is the number of points to read from the offset
- colour: uint16 (RGB565)
- significance: uint8
- Type: "N", "W", or "A" (node, way or area, as represented in openstreetmap)
Total: 16 bytes

Points:
- x - int16
- y - int16
Total: 4 bytes
