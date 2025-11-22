from arango import ArangoClient
import time

# Initialize the ArangoDB client and connect to your database
# client = ArangoClient()

client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

# Query all setFilter documents
getSetFiltersQuery = """
FOR doc IN objectSetFilterDocument
    RETURN doc
"""
setFilterDocs = db.aql.execute(getSetFiltersQuery, ttl=31536000)

# Identify edge collections that start with "object_"
edge_collections = [
    col['name'] for col in db.collections()
    if col['type'] == 'edge' and col['name'].startswith("object_")
]

print("Edge collections to process:", edge_collections)

object_setFilter_collection = db.collection('objectSetFilterDocument')

# --- Evolution tracking ---
processed_count = 0
start_time = time.time()

for setFilterDoc in setFilterDocs:
    joins_cost = {"parents_joins_cost": {}}
    attributs_list = []

    # Handle specific attributes
    if "mo:performed_in" in setFilterDoc['attribut_list']:
        attributs_list.append("mo:performed_in")
    if "mo:record_number" in setFilterDoc['attribut_list']:
        attributs_list.append("mo:record_number")

    # Add other attributes
    attributs_list += [
        item for item in setFilterDoc['attribut_list']
        .replace("mo:performed_in", "")
        .replace("mo:record_number", "")
        .split("_") if item
    ]

    joins_cost["attributs_elements"] = attributs_list
    joins_cost["attributs_count"] = len(attributs_list)
    set_filter = setFilterDoc['setFilter']

    # Compute parent join costs
    for attribut in attributs_list:
        edge_name = f"object_{attribut}"
        if edge_name in edge_collections:
            query = f"""
            FOR doc IN WatdivObjectDocument
                FILTER {set_filter} IN doc.list_object_setFilter
                FOR doc1, edge IN INBOUND doc `{edge_name}`
                    COLLECT WITH COUNT INTO count
                    RETURN count
            """
            cursor = db.aql.execute(query, ttl=31536000)
            count = cursor.next()
            if count != 0:
                joins_cost["parents_joins_cost"][attribut] = count

    # Update document
    object_setFilter_collection.update_match({'_key': setFilterDoc['_key']}, joins_cost)

    # --- Progress log (1 line per 100 docs) ---
    processed_count += 1
    if processed_count % 100 == 0:
        elapsed = time.time() - start_time
        avg = elapsed / processed_count
        print(f"[{time.strftime('%H:%M:%S')}] Processed: {processed_count} | Elapsed: {elapsed:.1f}s | Avg: {avg:.3f}s/doc")

# Final summary
total_time = time.time() - start_time
print(f"\n✅ Done. Total: {processed_count} setFilters | Time: {total_time:.1f}s | Avg: {total_time/max(processed_count,1):.3f}s/doc")
