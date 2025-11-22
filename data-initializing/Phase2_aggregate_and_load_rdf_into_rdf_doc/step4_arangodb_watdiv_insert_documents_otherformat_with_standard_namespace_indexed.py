import json
from collections import defaultdict

from arango import ArangoClient

import timeit

# Specify the path to your JSON file
# file_path_arango_watdiv10M_documents_with_standard_namespaces_otherformat = "watdiv/watdiv.100K/data-to-load/arango_watdiv100K_documents_with_standard_namespaces_otherformat.json"
file_path_arango_watdiv10M_documents_with_standard_namespaces_otherformat = "watdiv/watdiv.10M/data-to-load/watdiv10M_documents_with_standard_namespaces_otherformat.json"
# file_path_arango_watdiv_documents_splitted="ArangoDB/arango_documents_splitted_in_two.json"

# Open and load the JSON file
with open(file_path_arango_watdiv10M_documents_with_standard_namespaces_otherformat, 'r') as file:
    arango_watdiv_documents_json_list = json.load(file)

# with open(file_path_arango_watdiv_documents_splitted, 'r') as file1:
#     arango_watdiv_documents_splitted_json_list = json.load(file1)

    # Now, `data` is a Python dictionary or list containing the JSON data
    # print(json_list["results"]["bindings"])

    # Sample list of JSON objects


    # Convert and aggregate the data
    # aggregated_data = defaultdict(lambda: defaultdict(list))

    # for item in json_list["results"]["bindings"]:
    #     subject = item["x"]["value"]
    #     predicate = item["y"]["value"]
    #     obj = item["z"]["value"]
        
    #     aggregated_data[subject][predicate].append(obj)

    # # Convert the aggregated data to the desired format
    # result = [
    #     {
    #         "subject": subject,
    #         "vectors": [{"predicate": predicate, "object": objects} for predicate, objects in predicates.items()]
    #     }
    #     for subject, predicates in aggregated_data.items()
    # ]

    # print(aggregated_data.items()[0])

    # for subject, predicates in aggregated_data.items():
    #     print("subject="+subject+" predicates=")
    #     print(predicates)
    #     break

    # # Output the result
    # print(result)

    # Initialize the ArangoDB client
    # client = ArangoClient(hosts='http://localhost:8529')
    client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)


    # Connect to the "_system" database as root user (replace with your username and password)
    db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')

    # Connect to a specific database (replace 'your_database' with the name of your database)
    # db = client.db('your_database', username='root', password='your_password')

    # Verify the connection
    if db.has_collection('WatdivDocument'):

        print("Connected to the database and the collection WatdivDocument exists.")
        collection = db.collection('WatdivDocument')

        collection.truncate()

        # print(arango_watdiv_documents_json_list[0])

        print("Insertion in collection: WatdivDocument")
        collection.insert_many(arango_watdiv_documents_json_list)

        # print("Time to get all elements of lubm=")
        # execution_time = timeit.timeit(collection.all, number=1)
        # print(f"Execution time: {execution_time:.6f} seconds")
    else:
        print("Collection does not exist in the database.")

        # create collection with 3 shards and insert documents

        collection = db.create_collection('WatdivDocument', shard_count=3)

        print("Insertion in collection: WatdivDocument")
        collection.insert_many(arango_watdiv_documents_json_list)

    # if db.has_collection('watdiv_minitest_splitted_docs'):

    #     print("Connected to the database and the collection watdiv_minitest_splitted_docs exists.")
    #     collection = db.collection('watdiv_minitest_splitted_docs')

    #     collection.truncate()

    #     print("Insertion in collection: watdiv_minitest_splitted_docs")
    #     collection.insert_many(arango_watdiv_documents_splitted_json_list)

    #     # print("Time to get all elements of lubm=")
    #     # execution_time = timeit.timeit(collection.all, number=1)
    #     # print(f"Execution time: {execution_time:.6f} seconds")
    # else:
    #     print("Collection does not exist in the database.")

    # with open('aggregated_result.json', 'w') as file:
    #     json.dump(result, file, indent=4)



