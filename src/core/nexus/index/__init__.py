from etesian import Node, Sparse, Dense, Index

__all__ = ["Node", "Sparse", "Dense", "Index"]

nodes = [
    Node(content = "the world is beautiful", embedding = [1, 1, 0]),
    Node(content = "water is beautiful", embedding = [0, 0.5, 1]),
    Node(content = "world is full of water bodies", embedding = [0, 0, 1]),
    Node(content = "fire is expression", embedding = [0, 1, 0], metadata = {"file_name": "superlongfilename.txt"})
]

'''
i = Index()

for node in nodes:

    i.insert(node)

query = Node(content = "water vs fire", embedding = [0, 1, 1])


i.save("/environment/index")

i2 = Index()

i2.load("/environment/index")



for n in i2.search(query, 3):
    
    print(n[0].content, n[1])
'''
'''
s = Sparse()
d = Dense()

for node in nodes:

    s.insert(node)
    d.insert(node)

query = Node(content = "water vs fire", embedding = [0, 1, 1])

for n in s.search(query, 3):

    print(n[0].content, n[1])

print("===")

for n in d.search(query, 3):
    
    print(n[0].content, n[1])

d.save("/environment/index.bin")
d2 = Dense()
d2.load("/environment/index.bin")

s.save("/environment/index2.bin")
s2 = Sparse()
s2.load("/environment/index2.bin")


print("=====")

for n in d2.search(query, 3):
    
    print(n[0].content, n[1])


print("=====")

for n in s2.search(query, 3):
    
    print(n[0].content, n[1])
'''