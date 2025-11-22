from arango import ArangoClient
from itertools import combinations
import re
import time

# Initialize the ArangoDB client and connect to your database
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')


getSetFiltersQuery = """
FOR doc IN setFilterDocument
    FILTER !HAS(doc, "children_joins_cost")
    RETURN doc
"""

print("Fetching setFilter documents to process join counts...")

setFilterDocs=db.aql.execute(getSetFiltersQuery, ttl=31536000, batch_size=50000, count=True)

print("Fetched", setFilterDocs.count(), "setFilter documents to process.")
# Get all collections
collections = db.collections()


# edge_collections =["mo:performed_in", "sorg:trailer", "wsdbm:hasGenre", "wsdbm:likes", "mo:artist", "wsdbm:friendOf", "mo:conductor", "foaf:homepage", "gr:includes", "wsdbm:makesPurchase", "sorg:actor", "rev:hasReview", "wsdbm:purchaseFor", "sorg:director", "wsdbm:subscribes", "sorg:contactPoint", "wsdbm:follows", "sorg:author", "dc:Location", "rev:reviewer", "sorg:employee", "sorg:editor", "gr:offers"]

edge_collections =[]

for col in db.collections():
    if col['type'] == 'edge':
        edge_collections.append(col['name'])
        

print("Edge collections found:", edge_collections)

print("Starting to calculate join numbers per child and parent for each setFilter...")

setFilter_collection = db.collection('setFilterDocument')

processed_setFilter_count = 0

max_setFilter_count = setFilterDocs.count()

print("Total setFilter documents to process:", max_setFilter_count)

for setFilterDoc in setFilterDocs:
    joins_cost={"children_joins_cost":{}, "parents_joins_cost":{}, "not_forcibly_subject_type_join_children_joins_cost":{}}

    attributs_list = setFilterDoc['attributs_elements']

    set_filter=setFilterDoc['setFilter']
    
    for attribut in attributs_list:
        if attribut in edge_collections:
            child_joins_cost_query = f"""
            FOR doc IN WatdivDocument
                FILTER {set_filter} IN doc.list_setFilter
                FOR doc1, edge IN OUTBOUND doc `{attribut}`
                    COLLECT WITH COUNT INTO count
                    RETURN count
            """

            child_attribut_count=db.aql.execute(child_joins_cost_query, ttl=31536000)
            child_attribut_count=child_attribut_count.next()
            if child_attribut_count!=0:
                joins_cost["children_joins_cost"][attribut]=child_attribut_count

    # print("Calculating parent joins cost for setFilter:", setFilterDoc['setFilter'])

    for attribut in attributs_list:
        if attribut in edge_collections:
            # print("Processing edge collection for parent joins cost:", attribut)
            parent_joins_cost_query = f"""
            FOR doc IN WatdivDocument
                FILTER {set_filter} IN doc.list_setFilter
                FOR doc1, edge IN INBOUND doc `{attribut}`
                    COLLECT WITH COUNT INTO count
                    RETURN count
            """

            parent_attribut_count=db.aql.execute(parent_joins_cost_query, ttl=31536000)
        
            parent_attribut_count=parent_attribut_count.next()
            if parent_attribut_count!=0:
                joins_cost["parents_joins_cost"][attribut]=parent_attribut_count


    query = """
        LET attributes = @attributes
        LET results = (
            FOR attr IN attributes
                LET total = SUM(
                    FOR doc IN WatdivDocument
                        FILTER @set_filter IN doc.list_setFilter
                        RETURN LENGTH(doc[attr])
                )
                RETURN { attr: attr, total: total }
        )
        RETURN results
    """

    bind_vars = {
        "attributes": attributs_list,
        "set_filter": set_filter
    }

    # print("Calculating not forcibly subject type join children joins cost for setFilter:", setFilterDoc['setFilter'])

    cursor = db.aql.execute(query, bind_vars=bind_vars, ttl=31536000)
    results = cursor.next()

    joins_cost["not_forcibly_subject_type_join_children_joins_cost"] = {
        r["attr"]: r["total"] for r in results if r["total"] != 0}
    #print("joins_cost: ")
    #print(joins_cost)
    setFilter_collection.update_match({'_key': setFilterDoc['_key']},  joins_cost)

    processed_setFilter_count += 1
    if processed_setFilter_count % 100 == 0:
        now = time.time()
        if 'start_time' not in globals():
            globals()['start_time'] = now
            globals()['last_report_time'] = now
        interval = now - globals()['last_report_time']
        total = now - globals()['start_time']
        print(f"Processed setFilter: {processed_setFilter_count} / {max_setFilter_count} | Interval: {interval:.2f}s | Total: {total:.2f}s")
        globals()['last_report_time'] = now

    
