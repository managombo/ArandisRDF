from arango import ArangoClient
from itertools import combinations

# Initialize the ArangoDB client and connect to your database
# client = ArangoClient()
client = ArangoClient(hosts='http://localhost:8529', request_timeout=1200)

db = client.db('watdivGraphDBOneEdgePerPredicatePairDistributed', username='root', password='')



update_query="""
FOR doc IN WatdivDocument
  LET updated_doc = MERGE(
    doc,
    MERGE(
      FOR attr IN ATTRIBUTES(doc, true)
        FILTER IS_ARRAY(doc[attr])
        RETURN { [CONCAT(attr, '_count')]: LENGTH(doc[attr]) }
    )
  )
  UPDATE doc WITH updated_doc IN WatdivDocument
"""

setFilterDocs=db.aql.execute(update_query, ttl=31536000)



update_query="""
FOR doc IN WatdivObjectDocument
  LET updated_doc = MERGE(
    doc,
    MERGE(
      FOR attr IN ATTRIBUTES(doc, true)
        FILTER IS_ARRAY(doc[attr])
        RETURN { [CONCAT(attr, '_count')]: LENGTH(doc[attr]) }
    )
  )
  UPDATE doc WITH updated_doc IN WatdivObjectDocument
"""

setFilterDocs=db.aql.execute(update_query, ttl=31536000)
