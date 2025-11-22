from arango import ArangoClient

# ------------------------------------------------------------
# Connect to the database
# ------------------------------------------------------------
client = ArangoClient()
db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

# ------------------------------------------------------------
# Fetch all edge collections
# ------------------------------------------------------------
edge_collections = [
    col['name']
    for col in db.collections()
    if col['type'] == 'edge' and col['name'].startswith("pair_object_")
]

print(f"Found {len(edge_collections)} edge collections in the database.")

# ------------------------------------------------------------
# Drop each edge collection
# ------------------------------------------------------------
for name in edge_collections:
    try:
        db.delete_collection(name, ignore_missing=True)
        print(f"🗑️ Dropped edge collection: {name}")
    except Exception as e:
        print(f"⚠️ Failed to drop {name}: {e}")

print("\n✅ All edge collections have been processed.")
