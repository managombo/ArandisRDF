from arango import ArangoClient
from collections import defaultdict

# Connect to ArangoDB with your credentials
# client = ArangoClient(hosts='http://localhost:8529')
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)
db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

collection_name = "WatdivObjectDocument"
collection = db.collection(collection_name)

def should_index_attr(attr_name):
    if attr_name in ['object', 'list_setFilter']:
        return False
    if attr_name.endswith('_count'):
        return False
    if attr_name.startswith('_'):  # system attributes
        return False
    return True

# Detect attribute types
attr_types = defaultdict(lambda: 'scalar')  # default scalar


cursor = collection.all()

for doc in cursor:
    for attr, val in doc.items():
        if should_index_attr(attr):
            if isinstance(val, list):
                attr_types[attr] = 'array'

# Get existing hash indexes and their fields
existing_indexes = collection.indexes()
existing_hash_index_fields = set()

for idx in existing_indexes:
    if idx['type'] == 'hash':
        existing_hash_index_fields.update(idx['fields'])

# Create hash indexes
for attr, typ in attr_types.items():
    index_field = f"{attr}[*]" if typ == 'array' else attr
    if index_field not in existing_hash_index_fields:
        print(f"Creating hash index on: {index_field}")
        collection.add_hash_index(fields=[index_field])
    else:
        print(f"Hash index on '{index_field}' already exists, skipping.")

print("Index creation completed.")
