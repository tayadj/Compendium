import collections
import pathlib

import core.nexus
import core.cortex



class Engine:

    def __init__(self):

        self.nexus = core.nexus.Nexus()
        self.cortex = core.cortex.Cortex()

        self.build()

    def build(self):

        if pathlib.Path("/environment/storage/.meta").exists():

            self.nexus.index.load("/environment/storage/.meta/index")
        
        else:

            pathlib.Path("/environment/storage/.meta").mkdir()

            for unit, content in self.nexus.corpus.storage.items():

                for lesson in content.keys():

                    view = self.nexus.corpus.view(lesson[:-5])[lesson[:-5]]

                    for chunk in view["content"].split("\n\n"):

                        if chunk.strip():

                            document = (
                                f"{view["title"]}\n"
                                f"\n"
                                f"{view["description"]}\n"
                                f"\n"
                                f"{chunk}\n"
                            )
                            embedding = self.cortex.cognition.embedding(document)
                            node = core.nexus.index.Node(
                                content = document,
                                embedding = embedding
                            )

                            self.nexus.index.insert(node)

                for exercises in content.values():

                    for exercise in exercises:

                        view = self.nexus.corpus.view(exercise[:-5])[exercise[:-5]]

                        if view["type"] == "choice":

                            pass

                        if view["type"] == "essay":

                            document = (
                                f"Question: {view["content"]["question"]}\n"
                                f"\n"
                                f"Answer: {view["content"]["answer"]}\n"
                            )
                            embedding = self.cortex.cognition.embedding(document)
                            node = core.nexus.index.Node(
                                content = document,
                                embedding = embedding
                            )

                            self.nexus.index.insert(node)

                        if view["type"] == "match":

                            pass

            self.nexus.index.save("/environment/storage/.meta/index")

    def view(self, id):

        return self.nexus.view(id)

    def query(self, prompt):

        node = core.nexus.index.Node(
            content = prompt,
            embedding = self.cortex.cognition.embedding(prompt)
        )

        context = (
            f"You are a friendly assistant for AI-centered Compendium. Answer queries using only relevant knowledge below.\n"
            f"\n"
            f"Query: {prompt}\n"
            f"\n"
            f"Knowledge:\n"
            f"\n"
            f"{'\n\n---\n\n'.join([node.content for node, score in self.nexus.search(node, "dense", 5)])}"
        )

        answer = self.cortex.cognition.completion(context)

        return answer