#pragma once

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>



struct Node {

    public:

        Node(
            std::string content = "", 
            std::vector<float> embedding = {},
            std::map<std::string, std::string> metadata = {}
        ) : 
            id(++ID),
            content(content), 
            embedding(embedding),
            metadata(metadata)
        {}

        Node(
            int id,
            std::string content = "", 
            std::vector<float> embedding = {},
            std::map<std::string, std::string> metadata = {}
        ) : 
            id(id),
            content(content), 
            embedding(embedding),
            metadata(metadata)
        {}

        int id;
        std::string content;
        std::vector<float> embedding;
        std::map<std::string, std::string> metadata;
    
    private:

        static inline std::atomic<int> ID {};
};



class Sparse {

    public:

        Sparse() {}

        void info() {
            std::cout << "Sparse Index" << std::endl;
        }

        void save(const std::string& path) {
            std::ofstream stream(path, std::ios::binary);

            stream.write(reinterpret_cast<char*>(&volume), sizeof(volume));

            uint64_t lengthSize = static_cast<uint64_t>(length.size());
            stream.write(reinterpret_cast<const char*>(&lengthSize), sizeof(lengthSize));
            if (lengthSize) { stream.write(reinterpret_cast<const char*>(length.data()), static_cast<std::streamsize>(lengthSize * sizeof(int))); }

            uint64_t contentSize = static_cast<uint64_t>(content.size());
            stream.write(reinterpret_cast<const char*>(&contentSize), sizeof(contentSize));
            for (const Node& node : content) {
                stream.write(reinterpret_cast<const char*>(&node.id), sizeof(node.id));

                uint64_t nodeContentSize = static_cast<uint64_t>(node.content.size());
                stream.write(reinterpret_cast<const char*>(&nodeContentSize), sizeof(nodeContentSize));
                if (nodeContentSize) { stream.write(node.content.data(), static_cast<std::streamsize>(nodeContentSize)); }

                uint64_t nodeEmbeddingSize = static_cast<uint64_t>(node.embedding.size());
                stream.write(reinterpret_cast<const char*>(&nodeEmbeddingSize), sizeof(nodeEmbeddingSize));
                if (nodeEmbeddingSize) { stream.write(reinterpret_cast<const char*>(node.embedding.data()), static_cast<std::streamsize>(nodeEmbeddingSize * sizeof(float))); }

                uint64_t nodeMetadataSize = static_cast<uint64_t>(node.metadata.size());
                stream.write(reinterpret_cast<const char*>(&nodeMetadataSize), sizeof(nodeMetadataSize));
                for (const auto& item : node.metadata) {
                    uint64_t nodeMetadataKeySize = static_cast<uint64_t>(item.first.size());
                    stream.write(reinterpret_cast<const char*>(&nodeMetadataKeySize), sizeof(nodeMetadataKeySize));
                    if (nodeMetadataKeySize) { stream.write(item.first.data(), static_cast<std::streamsize>(nodeMetadataKeySize)); }

                    uint64_t nodeMetadataValueSize = static_cast<uint64_t>(item.second.size());
                    stream.write(reinterpret_cast<const char*>(&nodeMetadataValueSize), sizeof(nodeMetadataValueSize));
                    if (nodeMetadataValueSize) { stream.write(item.second.data(), static_cast<std::streamsize>(nodeMetadataValueSize)); }
                }
            }

            uint64_t indexSize = static_cast<uint64_t>(index.size());
            stream.write(reinterpret_cast<const char*>(&indexSize), sizeof(indexSize));
            for (const auto& item : index) {
                const std::string& term = item.first;

                uint64_t indexTokenSize = static_cast<uint64_t>(term.size());
                stream.write(reinterpret_cast<const char*>(&indexTokenSize), sizeof(indexTokenSize));
                if (indexTokenSize) { stream.write(term.data(), static_cast<std::streamsize>(indexTokenSize)); }

                uint64_t indexPostingSize = static_cast<uint64_t>(item.second.size());
                stream.write(reinterpret_cast<const char*>(&indexPostingSize), sizeof(indexPostingSize));
                for (const auto& posting : item.second) {
                    stream.write(reinterpret_cast<const char*>(&posting.first), sizeof(posting.first));
                    stream.write(reinterpret_cast<const char*>(&posting.second), sizeof(posting.second));
                }
            }

            return;
        }

        void load(const std::string& path) {
            std::ifstream stream(path, std::ios::binary);
        
            stream.read(reinterpret_cast<char*>(&volume), sizeof(volume));
        
            uint64_t lengthSize = 0;
            stream.read(reinterpret_cast<char*>(&lengthSize), sizeof(lengthSize));

            length.clear();
            length.resize(static_cast<size_t>(lengthSize));

            if (lengthSize) { stream.read(reinterpret_cast<char*>(length.data()), static_cast<std::streamsize>(lengthSize * sizeof(int))); }
        
            uint64_t contentSize = 0;
            stream.read(reinterpret_cast<char*>(&contentSize), sizeof(contentSize));
        
            content.clear();
            content.reserve(static_cast<size_t>(contentSize));
        
            for (uint64_t idx = 0; idx < contentSize; ++idx) {
                int nodeId = 0;
                stream.read(reinterpret_cast<char*>(&nodeId), sizeof(nodeId));
        
                uint64_t nodeContentSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeContentSize), sizeof(nodeContentSize));
                std::string nodeContent(static_cast<size_t>(nodeContentSize), '\0');
                if (nodeContentSize) { stream.read(nodeContent.data(), static_cast<std::streamsize>(nodeContentSize)); }
        
                uint64_t nodeEmbeddingSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeEmbeddingSize), sizeof(nodeEmbeddingSize));
                std::vector<float> nodeEmbedding(static_cast<size_t>(nodeEmbeddingSize));
                if (nodeEmbeddingSize) { stream.read(reinterpret_cast<char*>(nodeEmbedding.data()), static_cast<std::streamsize>(nodeEmbeddingSize * sizeof(float))); }
        
                uint64_t nodeMetadataSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeMetadataSize), sizeof(nodeMetadataSize));
                std::map<std::string, std::string> nodeMetadata;
                for (uint64_t meta = 0; meta < nodeMetadataSize; ++meta) {
                    uint64_t nodeMetadataKeySize = 0;
                    stream.read(reinterpret_cast<char*>(&nodeMetadataKeySize), sizeof(nodeMetadataKeySize));
                    std::string key(static_cast<size_t>(nodeMetadataKeySize), '\0');
                    if (nodeMetadataKeySize) { stream.read(key.data(), static_cast<std::streamsize>(nodeMetadataKeySize)); }
        
                    uint64_t nodeMetadataValueSize = 0;
                    stream.read(reinterpret_cast<char*>(&nodeMetadataValueSize), sizeof(nodeMetadataValueSize));
                    std::string value(static_cast<size_t>(nodeMetadataValueSize), '\0');
                    if (nodeMetadataValueSize) { stream.read(value.data(), static_cast<std::streamsize>(nodeMetadataValueSize)); }
        
                    nodeMetadata.emplace(key, value);
                }
        
                content.emplace_back(nodeId, nodeContent, nodeEmbedding, nodeMetadata);
            }
        
            uint64_t indexSize = 0;
            stream.read(reinterpret_cast<char*>(&indexSize), sizeof(indexSize));
        
            index.clear();
            index.reserve(static_cast<size_t>(indexSize));
        
            for (uint64_t idx = 0; idx < indexSize; ++idx) {
                uint64_t indexTokenSize = 0;
                stream.read(reinterpret_cast<char*>(&indexTokenSize), sizeof(indexTokenSize));
                std::string token(static_cast<size_t>(indexTokenSize), '\0');
                if (indexTokenSize) { stream.read(token.data(), static_cast<std::streamsize>(indexTokenSize)); }
        
                uint64_t indexPostingSize = 0;
                stream.read(reinterpret_cast<char*>(&indexPostingSize), sizeof(indexPostingSize));
        
                std::vector<std::pair<int, int>> postings;
                postings.reserve(static_cast<size_t>(indexPostingSize));
                for (uint64_t posting = 0; posting < indexPostingSize; ++posting) {
                    int indexPostingIdx = 0;
                    stream.read(reinterpret_cast<char*>(&indexPostingIdx), sizeof(indexPostingIdx));

                    int indexPostingFrequency = 0;
                    stream.read(reinterpret_cast<char*>(&indexPostingFrequency), sizeof(indexPostingFrequency));
        
                    postings.emplace_back(indexPostingIdx, indexPostingFrequency);
                }
        
                index.emplace(token, postings);
            }
        
            return;
        }

        void insert(const Node& node) {
            int idx = content.size();

            std::vector<std::string> tokens = tokenize(node.content);

            std::unordered_map<std::string, int> frequencies;
            for (const std::string& token : tokens) {
                ++frequencies[token];
            }

            for (const auto& item : frequencies){
                index[item.first].emplace_back(idx, item.second);
            }

            content.push_back(node);
            length.push_back(tokens.size());
            volume += tokens.size();
        }

        std::vector<std::pair<Node, float>> search(const Node& node, int size) {
            std::unordered_map<int, float> accumulated;
            float averaged = volume / content.size(); // int?

            for (const std::string& token : tokenize(node.content)) { 
                auto iterator = index.find(token);
                if (iterator != index.end()) {
                    const std::vector<std::pair<int, int>> entries = iterator->second;

                    double df = entries.size();
                    double idf = std::log(1 + (content.size() - df + 0.5) / (df + 0.5));

                    for (const std::pair<int, int>& entry : entries) {
                        float normalized = 1.0f - 0.75f + 0.75f * (length[entry.first] / averaged);
                        float tf = entry.second;

                        accumulated[entry.first] += idf * tf * (1.2f + 1.0f) / (tf + 1.2f * normalized);
                    }
                }
            }

            std::vector<std::pair<int, float>> scored(accumulated.begin(), accumulated.end());
            std::partial_sort(scored.begin(), scored.begin() + size, scored.end(), [](const std::pair<int, float>& x, const std::pair<int, float>& y) { return x.second > y.second; });
            scored.resize(size);

            std::vector<std::pair<Node, float>> result;
            for (const auto& item : scored) {
                result.emplace_back(content[item.first], item.second);
            }

            return result;
        }

    protected:

        std::vector<std::string> tokenize(const std::string& text) {
            std::vector<std::string> tokens;
            std::string token;

            std::istringstream stream(text);
            while (stream >> token) {
                tokens.push_back(token);
            }

            return tokens;
        }

        std::vector<int> length;
        int volume = 0;

    private:

        std::unordered_map<std::string, std::vector<std::pair<int, int>>> index;
        std::vector<Node> content;

};



class Dense {

    public:

        Dense() {}

        void info() {
            std::cout << "Dense Index" << std::endl;
        }

        void save(const std::string& path) {
            std::ofstream stream(path, std::ios::binary);

            stream.write(reinterpret_cast<const char*>(&sampleSizeInsert), sizeof(sampleSizeInsert));
            stream.write(reinterpret_cast<const char*>(&sampleSizeSearch), sizeof(sampleSizeSearch));
            stream.write(reinterpret_cast<const char*>(&maxConnections),   sizeof(maxConnections));
            stream.write(reinterpret_cast<const char*>(&globalMaxLevel),   sizeof(globalMaxLevel));
            stream.write(reinterpret_cast<const char*>(&currentMaxLevel),  sizeof(currentMaxLevel));
            stream.write(reinterpret_cast<const char*>(&entry),            sizeof(entry));

            uint64_t contentSize = static_cast<uint64_t>(content.size());
            stream.write(reinterpret_cast<const char*>(&contentSize), sizeof(contentSize));

            for (const Node& node : content) {
                stream.write(reinterpret_cast<const char*>(&node.id), sizeof(node.id));

                uint64_t nodeContentSize = static_cast<uint64_t>(node.content.size());
                stream.write(reinterpret_cast<const char*>(&nodeContentSize), sizeof(nodeContentSize));
                if (nodeContentSize) { stream.write(node.content.data(), static_cast<std::streamsize>(nodeContentSize)); }

                uint64_t nodeEmbeddingSize = static_cast<uint64_t>(node.embedding.size());
                stream.write(reinterpret_cast<const char*>(&nodeEmbeddingSize), sizeof(nodeEmbeddingSize));
                if (nodeEmbeddingSize) { stream.write(reinterpret_cast<const char*>(node.embedding.data()), static_cast<std::streamsize>(nodeEmbeddingSize * sizeof(float))); }

                uint64_t nodeMetadataSize = static_cast<uint64_t>(node.metadata.size());
                stream.write(reinterpret_cast<const char*>(&nodeMetadataSize), sizeof(nodeMetadataSize));
                for (const auto& item : node.metadata) {
                    uint64_t nodeMetadataKeySize = static_cast<uint64_t>(item.first.size());
                    stream.write(reinterpret_cast<const char*>(&nodeMetadataKeySize), sizeof(nodeMetadataKeySize));
                    if (nodeMetadataKeySize) { stream.write(item.first.data(), static_cast<std::streamsize>(nodeMetadataKeySize)); }

                    uint64_t nodeMetadataValueSize = static_cast<uint64_t>(item.second.size());
                    stream.write(reinterpret_cast<const char*>(&nodeMetadataValueSize), sizeof(nodeMetadataValueSize));
                    if (nodeMetadataValueSize) { stream.write(item.second.data(), static_cast<std::streamsize>(nodeMetadataValueSize)); }
                }
            }

            uint64_t indexSize = static_cast<uint64_t>(index.size());
            stream.write(reinterpret_cast<const char*>(&indexSize), sizeof(indexSize));

            for (const auto& level : index) {
                uint64_t levelSize = static_cast<uint64_t>(level.size());
                stream.write(reinterpret_cast<const char*>(&levelSize), sizeof(levelSize));

                for (const auto& idx : level) {
                    uint64_t idxSize = static_cast<uint64_t>(idx.size());
                    stream.write(reinterpret_cast<const char*>(&idxSize), sizeof(idxSize));
                    if (idxSize) { stream.write(reinterpret_cast<const char*>(idx.data()), static_cast<std::streamsize>(idxSize * sizeof(int))); }
                }
            }

            return;
        }

        void load(const std::string& path) {
            std::ifstream stream(path, std::ios::binary);

            stream.read(reinterpret_cast<char*>(&sampleSizeInsert), sizeof(sampleSizeInsert));
            stream.read(reinterpret_cast<char*>(&sampleSizeSearch), sizeof(sampleSizeSearch));
            stream.read(reinterpret_cast<char*>(&maxConnections),   sizeof(maxConnections));
            stream.read(reinterpret_cast<char*>(&globalMaxLevel),   sizeof(globalMaxLevel));
            stream.read(reinterpret_cast<char*>(&currentMaxLevel),  sizeof(currentMaxLevel));
            stream.read(reinterpret_cast<char*>(&entry),            sizeof(entry));
            
            uint64_t contentSize = 0;
            stream.read(reinterpret_cast<char*>(&contentSize), sizeof(contentSize));

            content.clear();
            content.reserve(static_cast<size_t>(contentSize));

            for (uint64_t idx = 0; idx < contentSize; ++idx) {
                int nodeId = 0;
                stream.read(reinterpret_cast<char*>(&nodeId), sizeof(nodeId));

                uint64_t nodeContentSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeContentSize), sizeof(nodeContentSize));
                std::string nodeContent(static_cast<size_t>(nodeContentSize), '\0');
                if (nodeContentSize) { stream.read(nodeContent.data(), static_cast<std::streamsize>(nodeContentSize)); }

                uint64_t nodeEmbeddingSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeEmbeddingSize), sizeof(nodeEmbeddingSize));
                std::vector<float> nodeEmbedding(static_cast<size_t>(nodeEmbeddingSize));
                if (nodeEmbeddingSize) { stream.read(reinterpret_cast<char*>(nodeEmbedding.data()), static_cast<std::streamsize>(nodeEmbeddingSize * sizeof(float))); }

                uint64_t nodeMetadataSize = 0;
                stream.read(reinterpret_cast<char*>(&nodeMetadataSize), sizeof(nodeMetadataSize));
                std::map<std::string, std::string> nodeMetadata;
                for (uint64_t meta = 0; meta < nodeMetadataSize; ++meta) {
                    uint64_t keySize = 0;
                    stream.read(reinterpret_cast<char*>(&keySize), sizeof(keySize));
                    std::string key(static_cast<size_t>(keySize), '\0');
                    if (keySize) { stream.read(key.data(), static_cast<std::streamsize>(keySize)); }

                    uint64_t valueSize = 0;
                    stream.read(reinterpret_cast<char*>(&valueSize), sizeof(valueSize));
                    std::string value(static_cast<size_t>(valueSize), '\0');
                    if (valueSize) { stream.read(value.data(), static_cast<std::streamsize>(valueSize)); }

                    nodeMetadata.emplace(key, value);
                }

                content.emplace_back(nodeId, nodeContent, nodeEmbedding, nodeMetadata);
            }

            uint64_t indexSize = 0;
            stream.read(reinterpret_cast<char*>(&indexSize), sizeof(indexSize));

            index.clear();
            index.resize(static_cast<size_t>(indexSize));

            for (uint64_t idx = 0; idx < indexSize; ++idx) {
                uint64_t levelSize = 0;
                stream.read(reinterpret_cast<char*>(&levelSize), sizeof(levelSize));

                index[idx].resize(static_cast<size_t>(levelSize));
                for (uint64_t _idx = 0; _idx < levelSize; ++_idx) {
                    uint64_t idSize = 0;
                    stream.read(reinterpret_cast<char*>(&idSize), sizeof(idSize));

                    index[idx][_idx].resize(static_cast<size_t>(idSize));
                    if (idSize) { stream.read(reinterpret_cast<char*>(index[idx][_idx].data()), static_cast<std::streamsize>(idSize * sizeof(int))); }
                }
            }

            return;
        }

        void insert(const Node& node) {
            int idx = content.size();

            int nodeLevel = std::min(globalMaxLevel, distribution(generator));

            content.push_back(node);
            index.emplace_back(nodeLevel + 1);

            if (entry == -1) {
                entry = idx;
                currentMaxLevel = nodeLevel;

                return;
            }

            int entryNode = entry;
            for (int currentLevel = currentMaxLevel; currentLevel > nodeLevel; --currentLevel) {
                entryNode = greedySearch(node.embedding, entryNode, currentLevel);
            }

            for (int currentLevel = std::min(nodeLevel, currentMaxLevel); currentLevel >= 0; --currentLevel) {
                std::vector<int> candidates = beamSearch(node.embedding, entryNode, currentLevel, sampleSizeInsert);
                std::vector<int> selected = selectNeighbors(node.embedding, candidates);

                for (int neighbor : selected) {
                    addEdge(currentLevel, idx, neighbor);
                    addEdge(currentLevel, neighbor, idx);

                    shrinkNeighbors(currentLevel, neighbor);
                }

                if (!candidates.empty()) {
                    entryNode = candidates[0];
                }
            }

            if (nodeLevel > currentMaxLevel) {
                entry = idx;
                currentMaxLevel = nodeLevel;
            }

            return;
        }

        std::vector<std::pair<Node, float>> search(const Node& node, int size) {
            const std::vector<float>& query = node.embedding;

            int entryNode = entry;
            for (int currentLevel = currentMaxLevel; currentLevel >= 1; --currentLevel) {
                entryNode = greedySearch(query, entryNode, currentLevel);
            }

            std::vector<int> found = beamSearch(query, entryNode, 0, sampleSizeSearch);

            std::vector<std::pair<float, int>> scored;
            for (int idx : found) { scored.emplace_back(distance(content[idx].embedding, query), idx); }
            std::sort(scored.begin(), scored.end());
            scored.resize(size);

            std::vector<std::pair<Node, float>> result;
            for (const auto& [dist, idx] : scored) {
                result.emplace_back(content[idx], 1.0f - dist);
            }

            return result;
        }

    protected:
        
        float distance(const std::vector<float>& x, const std::vector<float>& y) const {
            float dot = 0.0, normX = 0.0, normY = 0.0;
            for (size_t idx = 0; idx < x.size(); ++idx) {
                dot += x[idx] * y[idx];
                normX += x[idx] * x[idx];
                normY += y[idx] * y[idx];
            }
            return 1.0 - dot / (std::sqrt(normX) * std::sqrt(normY));
        }

        int greedySearch(const std::vector<float>& query, int entryNode, int entryLevel) const {
            int currentNode = entryNode;
            float currentDistance = distance(content[currentNode].embedding, query);

            bool transformed = true;
            while (transformed) {
                transformed = false;

                if (entryLevel >= index[currentNode].size()) { break; }
                for (int neighbor : index[currentNode][entryLevel]) {
                    float neighborDistance = distance(content[neighbor].embedding, query);
                    if (neighborDistance < currentDistance) {
                        currentDistance = neighborDistance;
                        currentNode = neighbor;
                        transformed = true;
                    }
                }
            }

            return currentNode;
        }

        std::vector<int> beamSearch(const std::vector<float>& query, int entryNode, int entryLevel, int sampleSize) const {
            int currentNode = entryNode;
            float currentDistance = distance(content[currentNode].embedding, query);

            std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>> closest;
            std::priority_queue<std::pair<float, int>> farthest;
            std::unordered_set<int> visited;

            closest.push(std::make_pair(currentDistance, currentNode));
            farthest.push(std::make_pair(currentDistance, currentNode));
            visited.insert(currentNode);

            while (!closest.empty()) {
                const auto [candidateDistance, candidateId] = closest.top();
                float worstDistance = farthest.top().first;
                closest.pop();

                if (candidateDistance > worstDistance && farthest.size() >= sampleSize) { break; }
                if (entryLevel >= index[candidateId].size()) { continue; }

                for (int neighbor : index[candidateId][entryLevel]) {
                    if (visited.count(neighbor) > 0) { continue; }

                    visited.insert(neighbor);
                    float neighborDistance = distance(content[neighbor].embedding, query);
                    worstDistance = farthest.top().first;

                    if (farthest.size() < sampleSize || neighborDistance < worstDistance) {
                        closest.push(std::make_pair(neighborDistance, neighbor));
                        farthest.push(std::make_pair(neighborDistance, neighbor));

                        if (farthest.size() > sampleSize) {
                            farthest.pop();
                        }
                    }
                }
            }

            std::vector<std::pair<float, int>> found;
            while (!farthest.empty()) {
                found.push_back(farthest.top());
                farthest.pop();
            }
            std::sort(found.begin(), found.end());

            std::vector<int> result;
            for (size_t idx = 0; idx < found.size(); ++idx) {
                result.push_back(found[idx].second);
            }

            return result;
        }

        std::vector<int> selectNeighbors(const std::vector<float>& query, const std::vector<int>& candidates) {
            std::vector<std::pair<float, int>> scored;
            for (int candidate : candidates) {
                scored.emplace_back(distance(content[candidate].embedding, query), candidate);
            }
            std::sort(scored.begin(), scored.end());

            std::vector<int> result;
            for (size_t idx = 0; idx < scored.size() && idx < maxConnections; ++idx) {
                result.push_back(scored[idx].second);
            }

            return result;
        }

        void shrinkNeighbors(int nodeLevel, int nodeIdx) {
            std::vector<int>& nodeNeighbors = index[nodeIdx][nodeLevel];

            if (nodeNeighbors.size() <= maxConnections) {
                return;
            }

            std::vector<std::pair<float, int>> scored;
            for (int neighbor : nodeNeighbors) {
                scored.emplace_back(distance(content[neighbor].embedding, content[nodeIdx].embedding), neighbor);
            }
            std::sort(scored.begin(), scored.end());

            nodeNeighbors.clear();
            for (size_t idx = 0; idx < maxConnections; ++idx) {
                nodeNeighbors.push_back(scored[idx].second);
            }

            return;
        }

        void addEdge(int level, int from, int to) {
            if (level >= index[from].size()) {
                index[from].resize(level + 1);
            }

            std::vector<int>& list = index[from][level];
            if (std::find(list.begin(), list.end(), to) == list.end()) {
                list.push_back(to);
            }
        }

        std::geometric_distribution<int> distribution{1 - 0.5};
        std::mt19937 generator{std::random_device{}()};

        int sampleSizeInsert = 256;
        int sampleSizeSearch = 64;
        int maxConnections = 16;
        int globalMaxLevel = 4;
        int currentMaxLevel = 0;
        int entry = -1;

    private:

        std::vector<std::vector<std::vector<int>>> index;
        std::vector<Node> content;

};



class Index {

    public:

        Sparse sparse;
        Dense dense;

        Index() {}

        void info() {
            std::cout << "Index" << std::endl;
        }

        void save(const std::string& path) {
            sparse.save(path + ".sparse");
            dense.save(path + ".dense");
        }

        void load(const std::string& path) {
            sparse.load(path + ".sparse");
            dense.load(path + ".dense");
        }

        void insert(const Node& node) {
            dense.insert(node);
            sparse.insert(node);

            return;
        }

        std::vector<std::pair<Node, float>> search(const Node& node, const std::string& mode, int size) {
            std::vector<std::pair<Node, float>> result;

            if (mode == "sparse") {
                result = sparse.search(node, size);
            }

            if (mode == "dense") {
                result = dense.search(node, size);
            }

            if (mode == "hybrid") {
                auto evaluate = [&](const std::vector<std::pair<Node, float>>& hits) {
                    for (size_t idx = 0; idx < hits.size(); ++idx) {
                        float score = 1.0f / (60.f + (idx + 1));
                        auto iterator = std::find_if(result.begin(), result.end(), [&](const auto& candidate) { return candidate.first.content == hits[idx].first.content; });
                        if (iterator == result.end()) {
                            result.emplace_back(hits[idx].first, score);
                        } else {
                            iterator->second += score;
                        }
                    }
                };
                
                evaluate(sparse.search(node, size));
                evaluate(dense.search(node, size));

                std::sort(result.begin(), result.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
            }

            return result;
        }

};