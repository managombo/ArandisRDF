import time
from datetime import timedelta
from arango import ArangoClient
from itertools import combinations

# Initialize the ArangoDB client and connect to your database
# client = ArangoClient()
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

source_collection = db.collection('WatdivObjectDocument')
target_collection = db.collection('objectSetFilterDocument')

# --- Helper function: get current max setFilter ---
def get_max_setfilter():
    query = """
    FOR doc IN objectSetFilterDocument
        COLLECT AGGREGATE maxFilter = MAX(doc.setFilter)
        RETURN maxFilter
    """
    result = db.aql.execute(query)
    max_filter = list(result)
    return max_filter[0] if max_filter and max_filter[0] else 0

# --- Initialize counter based on max setFilter ---
set_filter_count = get_max_setfilter()

query3 = """
    FOR doc IN objectSetFilterDocument
        FILTER HAS(doc, 'occurrences_count')
        COLLECT AGGREGATE maxFilter = MAX(doc.setFilter)
        RETURN maxFilter
"""
startSetFilter = db.aql.execute(query3, ttl=31536000).next()
startSetFilter = startSetFilter + 1 if startSetFilter is not None else 0



print(f"\nStarting process from setFilter {startSetFilter} to {set_filter_count}\n")

# --- Start global timer ---
global_start_time = time.time()

# --- Main loop ---
total_to_process = set_filter_count - startSetFilter + 1

for i, setFilterIndice in enumerate(range(startSetFilter, set_filter_count + 1), start=1):
    step_start_time = time.time()

    # Count occurrences in WatdivObjectDocument
    query1 = f"""
        FOR doc IN WatdivObjectDocument
            FILTER {setFilterIndice} IN doc.list_object_setFilter
            COLLECT WITH COUNT INTO count
            RETURN count
    """
    countCursor = db.aql.execute(query1, ttl=31536000)
    count = countCursor.next()

    # Update objectSetFilterDocument with occurrences_count
    query2 = f"""
        FOR doc IN objectSetFilterDocument
            FILTER doc.setFilter == {setFilterIndice}
            UPDATE doc WITH MERGE(doc, {{ occurrences_count: {count}}}) IN objectSetFilterDocument
    """
    db.aql.execute(query2, ttl=31536000)

    # --- Timing and progress ---
    step_duration = time.time() - step_start_time
    elapsed = time.time() - global_start_time
    avg_time_per_item = elapsed / i
    remaining_items = total_to_process - i
    eta = timedelta(seconds=int(remaining_items * avg_time_per_item))

    if setFilterIndice % 100 == 0 or setFilterIndice == set_filter_count:
        print(f"Processed {i}/{total_to_process} (setFilter={setFilterIndice}) "
              f"| Step time: {step_duration:.2f}s "
              f"| Elapsed: {timedelta(seconds=int(elapsed))} "
              f"| ETA: {eta}")

# --- End of script ---
total_time = time.time() - global_start_time
print(f"\n✅ Finished processing {total_to_process} setFilters in {timedelta(seconds=int(total_time))}\n")
