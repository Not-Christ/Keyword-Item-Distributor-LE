#pragma once

#include <functional>

template <typename Value, typename Comparator = std::less<Value>>
class DependencyResolver
{
	struct Node
	{
		const Value       value;
		const Comparator& comparator;
		std::vector<Node*> dependencies{};
		bool              isResolved;
		std::uint32_t     visitMark{ 0 };

		Node(Value value, const Comparator& comparator) :
			value(std::move(value)), comparator(comparator), isResolved(false) {}
		~Node() = default;

		bool operator==(const Node& other) const { return this->value == other.value; }

		bool operator<(const Node& other) const
		{
			if (this->dependencies.size() < other.dependencies.size()) {
				return true;
			}
			if (this->dependencies.size() == other.dependencies.size()) {
				return comparator(this->value, other.value);
			}
			return false;
		}
	};

	struct node_less
	{
		bool operator()(const Node* lhs, const Node* rhs) const { return *lhs < *rhs; }
	};

	const Comparator  comparator;
	Map<Value, Node*> nodes{};

	void resolveNode(Node* const node, std::vector<Value>& result) const
	{
		if (node->isResolved) {
			return;
		}
		for (const auto& dependency : node->dependencies) {
			resolveNode(dependency, result);
		}
		result.push_back(node->value);
		node->isResolved = true;
	}

	enum class AddResult
	{
		kAdded,
		kSelfReference,
		kCyclic,
		kSuperfluous
	};

	std::uint32_t      visitEpoch{ 0 };
	std::vector<Node*> searchStack{};

	void newSearch()
	{
		if (++visitEpoch == 0) {
			for (const auto& [value, node] : nodes) {
				node->visitMark = 0;
			}
			visitEpoch = 1;
		}
	}

	bool reaches(Node* const from, const Node* const target)
	{
		newSearch();
		searchStack.clear();
		searchStack.push_back(from);
		from->visitMark = visitEpoch;

		while (!searchStack.empty()) {
			const Node* current = searchStack.back();
			searchStack.pop_back();
			for (const auto& dependency : current->dependencies) {
				if (dependency == target) {
					return true;
				}
				if (dependency->visitMark != visitEpoch) {
					dependency->visitMark = visitEpoch;
					searchStack.push_back(dependency);
				}
			}
		}
		return false;
	}

	AddResult tryAddDependency(Node* const parentNode, Node* const dependencyNode)
	{
		if (parentNode == dependencyNode) {
			return AddResult::kSelfReference;
		}
		if (reaches(dependencyNode, parentNode)) {
			return AddResult::kCyclic;
		}
		if (reaches(parentNode, dependencyNode)) {
			return AddResult::kSuperfluous;
		}
		parentNode->dependencies.push_back(dependencyNode);
		return AddResult::kAdded;
	}

	bool findPath(const Node* const from, const Node* const target, std::stack<Value>& path)
	{
		if (std::ranges::find(from->dependencies, target) != from->dependencies.end()) {
			path.push(target->value);
			path.push(from->value);
			return true;
		}
		for (const auto& dependency : from->dependencies) {
			if (dependency->visitMark == visitEpoch) {
				continue;
			}
			if (findPath(dependency, target, path)) {
				path.push(from->value);
				return true;
			}
			dependency->visitMark = visitEpoch;
		}
		return false;
	}

	std::stack<Value> cyclicPath(Node* const parentNode, Node* const dependencyNode)
	{
		std::stack<Value> path;
		newSearch();
		findPath(dependencyNode, parentNode, path);
		path.push(parentNode->value);
		return path;
	}

	Node* getOrCreateNode(const Value& value)
	{
		if (const auto it = nodes.find(value); it != nodes.end()) {
			return it->second;
		}
		const auto node = new Node(value, comparator);
		nodes.try_emplace(value, node);
		return node;
	}

public:
	DependencyResolver(const Comparator comparator = Comparator()) :
		comparator(std::move(comparator)) {}

	~DependencyResolver()
	{
		for (const auto& pair : nodes) {
			delete pair.second;
		}
	}

	void AddDependency(const Value& lhs, const Value& rhs)
	{
		const auto parentNode = getOrCreateNode(lhs);
		const auto dependencyNode = getOrCreateNode(rhs);

		switch (tryAddDependency(parentNode, dependencyNode)) {
		case AddResult::kSelfReference:
			REX::WARN("\t\tINFO - {} is referencing itself", describe(lhs));
			break;
		case AddResult::kCyclic:
			{
				auto               path = cyclicPath(parentNode, dependencyNode);
				std::ostringstream os;
				os << path.top();
				path.pop();
				while (!path.empty()) {
					os << " -> " << path.top();
					path.pop();
				}
				REX::WARN("\t\tINFO - {} and {} may depend on each other. Distribution might not work as expected. Ignore if using names as wildcards", describe(lhs), describe(rhs));
				REX::WARN("\t\t\tFull path: {}", os.str());
			}
			break;
		default:
			break;
		}
	}

	void AddIsolated(const Value& value)
	{
		if (!nodes.contains(value)) {
			nodes.try_emplace(value, new Node(value, comparator));
		}
	}

	[[nodiscard]] std::vector<Value> Resolve() const
	{
		std::vector<Value> result;
		std::vector<Node*> orderedNodes;
		orderedNodes.reserve(nodes.size());

		for (const auto& pair : nodes) {
			orderedNodes.push_back(pair.second);
		}
		std::sort(orderedNodes.begin(), orderedNodes.end(), node_less());

		const auto value_less = [this](const Node* lhs, const Node* rhs) {
			return comparator(lhs->value, rhs->value);
		};
		for (const auto& node : orderedNodes) {
			std::ranges::sort(node->dependencies, value_less);
			node->isResolved = false;
		}

		for (const auto& node : orderedNodes) {
			resolveNode(node, result);
		}
		return result;
	}
};
