from arango import ArangoClient

# Initialize the ArangoDB client
# client = ArangoClient()
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

# Connect to the '_system' database as root user
db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


subject_vertex_collection = db.collection('WatdivDocument')
subject_setfilter_vertex_collection = db.collection('setFilterDocument')
object_vertex_collection = db.collection('WatdivObjectDocument')
object_setfilter_vertex_collection = db.collection('objectSetFilterDocument')


# Add different types of indexes to the vertex collection

# 1. Hash Index
# hash_index = vertex_collection.add_hash_index(fields=['field1'], unique=False)
# print("Hash Index:", hash_index)

# # 2. Skiplist Index
# skiplist_index = vertex_collection.add_skiplist_index(fields=['field2'], unique=False, sparse=True)
# print("Skiplist Index:", skiplist_index)

# 3. Persistent Index
# persistent_index = vertex_collection.add_persistent_index(fields=['setFilter'], unique=False, sparse=True)

#########################################################################################################################
# Composite unique index on '_key' and 'subject' because '_key' must be part of unique indexes in distributed collections
#########################################################################################################################

# persistent_index = subject_vertex_collection.add_hash_index(fields=['_key','subject'], unique=True, sparse=False)
persistent_index = subject_vertex_collection.add_hash_index(fields=['subject'], unique=True, sparse=False)
persistent_index = subject_vertex_collection.add_hash_index(fields=['list_setFilter[*]'])
# persistent_index = subject_setfilter_vertex_collection.add_hash_index(fields=['_key','setFilter'], unique=True, sparse=False)
persistent_index = subject_setfilter_vertex_collection.add_hash_index(fields=['setFilter'], unique=True, sparse=False)
# persistent_index = object_vertex_collection.add_hash_index(fields=['_key','object'], unique=True, sparse=False)
persistent_index = object_vertex_collection.add_hash_index(fields=['object'], unique=True, sparse=False)
persistent_index = object_vertex_collection.add_hash_index(fields=['list_object_setFilter[*]'])
# persistent_index = object_setfilter_vertex_collection.add_hash_index(fields=['_key','setFilter'], unique=True, sparse=False)
persistent_index = object_setfilter_vertex_collection.add_hash_index(fields=['setFilter'], unique=True, sparse=False)
# persistent_index = vertex_collection.add_persistent_index(fields=['gr:offers[*]'], unique=False, sparse=True)
# print("Persistent Index:", persistent_index)

# vertex_collection.delete_index("idx_1810143486439063552")
# print(f"Index idx_1810143486439063552 removed successfully.")

# vertex_collection.delete_index("idx_1810140667340390400")
# print(f"Index idx_1810143486439063552 removed successfully.")


# 4. Fulltext Index
# fulltext_index = vertex_collection.add_fulltext_index(fields=['text_field'], min_length=3)
# print("Fulltext Index:", fulltext_index)

# # 5. Geo Index
# geo_index = vertex_collection.add_geo_index(fields=['latitude', 'longitude'], geo_json=True)
# print("Geo Index:", geo_index)


# # List all indexes in the vertex collection
# indexes = vertex_collection.indexes()
# print("Indexes in the collection:", indexes)

# # Example: Remove a specific index by its ID
# # Assuming you want to remove the first index in the list (just an example)
# index_id = indexes[1]['id']  # You can select any index by its position or ID
# print("Removing index with ID:", index_id)
