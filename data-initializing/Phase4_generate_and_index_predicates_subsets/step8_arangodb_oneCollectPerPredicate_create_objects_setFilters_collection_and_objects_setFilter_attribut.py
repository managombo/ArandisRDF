from arango import ArangoClient
from itertools import combinations
from datetime import datetime

# Initialize the ArangoDB client and connect to your database
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)
db = client.db('/watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

## Create a new graph
# if not db.has_graph('watdiv10MGraph'):
#     graph = db.create_graph('watdiv10MGraph')
# else:
#     graph = db.graph('watdiv10MGraph')

# Reference the collections
# source_collection = graph.vertex_collection('WatdivDocument')
source_collection = db.collection('WatdivObjectDocument')
if not db.has_collection('objectSetFilterDocument'):
    # db.create_collection(name="objectSetFilterDocument", shard_count=3)
    db.create_collection(name="objectSetFilterDocument")

target_collection = db.collection('objectSetFilterDocument')

# Get the current maximum setFilter value from the target collection
def get_max_setfilter():
    query = """
    FOR doc IN objectSetFilterDocument
        COLLECT AGGREGATE maxFilter = MAX(doc.setFilter)
        RETURN maxFilter
    """
    result = db.aql.execute(query)
    max_filter = list(result)
    # print("max_filter", end="")
    # print(max_filter)
    return max_filter[0] if max_filter[0] else 0
 
 
print("Getting max setFilter...")

# Initialize the counter based on the maximum setFilter in the target collection
set_filter_counter = get_max_setfilter()

print("Current max setFilter is:", set_filter_counter)


# Function to check if a combination exists and retrieve its setFilter
def get_setfilter_for_combination(attrib_list):
    query = """
    FOR doc IN objectSetFilterDocument
        FILTER doc.attribut_list == @attrib_list
        RETURN doc.setFilter
    """
    result = db.aql.execute(query, bind_vars={'attrib_list': attrib_list})
    result_list = list(result)

    # print("result list:", end="")
    # print(result_list)
    return result_list[0] if len(result_list)>0 else None

# Function to generate attribute combinations
# def generate_combinations(doc):
#     attrib_values = []
#     #print("doc.items(): ")
#     #print(doc.items())
#     for key in doc:
#         if key != '_key' and key != 'subject' and key != '_id' and key!= "list_setFilter" and key != "0" and key != '_rev' and not key.endswith("_count"):
#             attrib_values.append(key)
    
#     #print("attrib_values", end="")
#     #print(attrib_values)
#     # Get sorted combinations of attributes
#     # attrib_combinations = ['_'.join(sorted(comb)) for r in range(1, len(attrib_values)+1)
#     #                        for comb in combinations(attrib_values, r)]
#     attrib_combinations = [
#         '_'.join(sorted(comb))
#         for r in range(1, min(len(attrib_values), 12) + 1)
#         for comb in combinations(attrib_values, r)
#     ]
#     return attrib_combinations



def generate_combinations(doc):
    attrib_values = [
        key for key in doc
        if key not in ['_key', '_id', '_rev', 'subject', 'object', 'list_setFilter', '0', 'list_fullSetFilter', 'list_limitedFullSetFilter', 'list_limited10FullSetFilter', 'list_limited6FullSetFilter']
        and not key.endswith('_count')
    ]

    results = []

    for r in range(1, min(len(attrib_values), 6) + 1):
        for comb in combinations(attrib_values, r):
            sorted_comb = sorted(comb)
            concat_str = '_'.join(sorted_comb)
            results.append([concat_str, sorted_comb, len(sorted_comb)])

    return results




#print("start")
# Fetch documents from the source collection

# AQL query to get all documents from the source collection

dict_set_filter={}

getSetFiltersQuery = """
FOR doc IN objectSetFilterDocument
    RETURN doc
"""

print("Loading existing fullSetFilters into memory...")

dict_set_filter = {doc['attribut_list']:doc['setFilter'] for doc in db.aql.execute(getSetFiltersQuery, ttl=31536000, batch_size=50000)}

print("Loaded", len(dict_set_filter), "fullSetFilters.")

# query = """
# FOR doc IN WatdivObjectDocument
#     FILTER !HAS(doc, 'list_limited6FullSetFilter')
#     RETURN doc
# """


# # AQL query to count documents missing 'list_limited6FullSetFilter'
# query1 = """
# RETURN COUNT(
#     FOR doc IN WatdivObjectDocument
#         FILTER !HAS(doc, 'list_limited6FullSetFilter')
#         RETURN 1
# )
# """

query = """
FOR doc IN WatdivObjectDocument
    RETURN doc
"""


# AQL query to count documents missing 'list_limited6FullSetFilter'
query1 = """
RETURN COUNT(
    FOR doc IN WatdivObjectDocument
        RETURN 1
)
"""

print("Counting documents to process...")

# Execute the query
cursor = db.aql.execute(query1)

# Extract and print the count
count_doc_to_process = list(cursor)[0]

print("Total documents to process:", count_doc_to_process)


# Execute the query with a very high TTL (e.g., 1 year in seconds)
source_documents = db.aql.execute(query, ttl=31536000, batch_size=100)
# source_documents = db.aql.execute(query, ttl=31536000, batch_size=5000)
# source_documents = source_collection.all()

doc_count = 0

print("Starting processing documents...")

# Iterate over documents, generate combinations, and insert/update each combination
for doc in source_documents:
    #print("start1")
    #print(doc)
    attrib_combinations = generate_combinations(doc)

    doc_count += 1

    if doc_count % 200 == 0:
        print(f"{datetime.now().strftime('%Y-%m-%d %H:%M:%S')} - Processed {doc_count} documents/{count_doc_to_process}")

    # print("doc keys: ", end="")
    # print(doc.keys())
    # print("attrib_combinations: ", end="")
    # print(attrib_combinations)
    #print("start2")
    list_set_filter = []

    for attrib in attrib_combinations:
        # Check if the combination already exists and get the setFilter value
        # existing_set_filter = get_setfilter_for_combination(attrib)
        
        #print("existing_set_filter: ", end="")
        #print(existing_set_filter)
        
        # if existing_set_filter is not None:
        if attrib[0] in dict_set_filter:
            # Combination already exists, use the existing setFilter
            list_set_filter.append(dict_set_filter[attrib[0]])
        else:
            # Combination does not exist, increment the counter and insert a new document
            set_filter_counter += 1
            # set_filter_value = set_filter_counter
            dict_set_filter[attrib[0]]=set_filter_counter

            # Insert new combination with setFilter into the target collection
            target_collection.insert({
                'attribut_list': attrib[0],
                'attributs_elements': attrib[1],
                'attributs_count': attrib[2],
                'setFilter': set_filter_counter
            })
            
            # Add the new setFilter to the setFilters list
            list_set_filter.append(set_filter_counter)

    
    source_collection.update({'_key': doc['_key'],  'list_object_setFilter': list_set_filter})