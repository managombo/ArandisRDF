import redis
import json
from arango import ArangoClient

# Connect to Redis using the Unix socket
# redis_sock = redis.Redis(unix_socket_path='/tmp/redis.sock')
redis_sock = redis.Redis(unix_socket_path='/var/run/redis/redis-server.sock')



# Initialize the ArangoDB client
client = ArangoClient()

# Connect to the database
# db = client.db('watdivGraphDB', username='root', password='')

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


arango_attribute_shortcut_in_redis_keys={
    "children_joins_cost": "cjc",
    "not_forcibly_subject_type_join_children_joins_cost": "nscjc",
    "parents_joins_cost": "pjc"
}

# correspondance between ArangoDb collection and Redis keys start string
correspondance_arango_collection_to_redis_keys_start={
    "setFilterDocument": "sf",
    "objectSetFilterDocument": "osf",
    "WatdivDocument":"wd",
    "WatdivObjectDocument":"wod",
    "objectAsAlSoSubjectSetFilterDocument": "oaassf"
}
# shortcut for redis keys: if key starts with sf -> setfilter, osf -> objectSetFilter
# Access the collection where you want to insert the documents
# arangodb_collection_name='setFilterDocument'
# # collection = graph.vertex_collection(arangodb_collection_name)

################################################################################################################
arangodb_collection_name='setFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    for join_category in arango_attribute_shortcut_in_redis_keys.keys():
        if setFilter[join_category]:
            for attr, join_val in setFilter[join_category].items():
                if join_val:
                    counter+=1
                    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+":"+arango_attribute_shortcut_in_redis_keys[join_category]+":"+attr, join_val)
                    if counter%500 == 0:
                        print(counter)
                        pipeline.execute()
pipeline.execute()

################################################################################################################

arangodb_collection_name='setFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    counter+=1
    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+"_setfilter_val", setFilter["setFilter"])
    if counter%500 == 0:
        print(counter)
        pipeline.execute()
pipeline.execute()


################################################################################################################

arangodb_collection_name='setFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    counter+=1
    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+"_setfilter_occurrences_count", setFilter["occurrences_count"])
    if counter%500 == 0:
        print(counter)
        pipeline.execute()
pipeline.execute()


################################################################################################################

arangodb_collection_name='objectSetFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

# setFilter_cursor = collection.all(batch_size=100)

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    for join_category in arango_attribute_shortcut_in_redis_keys.keys():
        if join_category in setFilter:
            for attr, join_val in setFilter[join_category].items():
                if join_val:
                    counter+=1
                    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+":"+arango_attribute_shortcut_in_redis_keys[join_category]+":"+attr, join_val)
                    if counter%500 == 0:
                        print(counter)
                        pipeline.execute()
pipeline.execute()


################################################################################################################

arangodb_collection_name='objectSetFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    counter+=1
    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+"_object_setfilter_val", setFilter["setFilter"])
    if counter%500 == 0:
        print(counter)
        pipeline.execute()
pipeline.execute()

################################################################################################################

arangodb_collection_name='objectSetFilterDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    counter+=1
    pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+"_object_setfilter_occurrences_count", setFilter["occurrences_count"])
    if counter%500 == 0:
        print(counter)
        pipeline.execute()
pipeline.execute()

################################################################################################################
arangodb_collection_name='WatdivDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""


setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    # print(setFilter.items())
    for attr, children_count_per_attribut in {attr:attr_count for attr,attr_count in setFilter.items() if (not attr.startswith("list_setFilter") and attr.endswith("_count"))}.items():
        if children_count_per_attribut:
            counter+=1
            pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["subject"]+":"+attr, children_count_per_attribut)
            if counter%500 == 0:
                print(counter)
                pipeline.execute()
pipeline.execute()


################################################################################################################
arangodb_collection_name='WatdivObjectDocument'

query =f"""
FOR doc IN {arangodb_collection_name}
    RETURN doc
"""

# setFilter_cursor = collection.all(batch_size=100)

setFilter_cursor=db.aql.execute(query, batch_size=500)

pipeline = redis_sock.pipeline()
counter=0
for setFilter in setFilter_cursor:
    # print(setFilter.items())
    for attr, children_count_per_attribut in {attr:attr_count for attr,attr_count in setFilter.items() if (not attr.startswith("list_object_setFilter") and attr.endswith("_count"))}.items():
        if children_count_per_attribut:
            counter+=1
            pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["object"]+":"+attr, children_count_per_attribut)
            if counter%500 == 0:
                print(counter)
                pipeline.execute()
pipeline.execute()

################################################################################################################

# arangodb_collection_name='objectAsAlSoSubjectSetFilterDocument'

# query =f"""
# FOR doc IN {arangodb_collection_name}
#     RETURN doc
# """

# # setFilter_cursor = collection.all(batch_size=100)

# setFilter_cursor=db.aql.execute(query, batch_size=500)

# pipeline = redis_sock.pipeline()
# counter=0
# for setFilter in setFilter_cursor:
#     for attr, join_val in setFilter["parents_joins_cost"].items():
#         if join_val:
#             counter+=1
#             pipeline.set(correspondance_arango_collection_to_redis_keys_start[arangodb_collection_name]+"_"+setFilter["attribut_list"]+":"+arango_attribute_shortcut_in_redis_keys["parents_joins_cost"]+":"+attr, join_val)
#             if counter%500 == 0:
#                 print(counter)
#                 pipeline.execute()
# pipeline.execute()


################################################################################################################