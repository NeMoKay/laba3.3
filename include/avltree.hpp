#pragma once
#include <iostream>
#include <stdexcept>
#include <stack>
#include <string>
#include <algorithm>
#include <type_traits>
#include <concepts>


template <typename F, typename T>
concept Mapper = std::is_invocable_r_v<T, F, T>;

template <typename F, typename T>
concept Reducer = std::is_invocable_r_v<T, F, T, T>;

template <typename E>
concept IEnumerator = requires(E e){
    e.MoveNext();
    e.Current();
    e.Reset();
};

template <typename C>
concept IEnumerable = requires(C c){
    c.GetEnumerator();
};


template <typename Key, typename Value = Key>
class AVLTree{
private:
    struct Node{
        Node(const Key& k, const Value& v);
        bool operator==(const Node& other) const;

        Key key;
        Value val;

        Node* left;
        Node* right;

        int height;
    };
    Node* root = nullptr;

    int getHeight(Node* node);
    int set_new_hight(Node* node);
    int balance_factor(Node* node);

    void left_spin(Node*& node);
    void right_spin(Node*& node);
    void balance(Node*& node);

    Node* copy_tree(Node* node) const;
    Node* delete_tree(Node* node);
    Node* locate(const Key& key) const;
    void insert_rec(Node*& ptr, const Key& key, const Value& val);
    void remove_rec(Node*& ptr, const Key& key);

    int len_rec(Node* node) const;

    static void traverse_string(const std::string& order);
    template <typename Func> 
    void traverse_rec(Node* node, const std::string& order, Func action) const; 

    bool IfInSubTree_rec(Node* node1, Node* node2) const;

    

public:
    AVLTree() = default;
    AVLTree(const AVLTree& other);
    AVLTree(AVLTree&& other) noexcept;

    AVLTree& operator=(const AVLTree& other);
    AVLTree& operator=(AVLTree&& other) noexcept;
    ~AVLTree();

    bool operator==(const AVLTree<Key, Value>& other) const;
    bool operator!=(const AVLTree<Key, Value>& other) const;



    void insert(const Key& key, const Value& val);
    void insert(const Key& key);

    void remove(const Key& key);
    Value search(const Key& key) const;
    bool key_be(const Key& key) const;

    int len() const;
    bool IsEmpty() const;
    Value Get(int index) const;

    template <typename Func> 
    void traverse(const std::string& order, Func action) const;


    AVLTree* TakeSubTree(const Key& key) const;
    bool IfInSubTree(const AVLTree<Key, Value>& sub) const;


    template <Mapper<Value> Func>
    AVLTree<Key, Value>* map(Func f) const;

    template <std::predicate<Value> Predicate>
    AVLTree<Key, Value>* where(Predicate p) const;

    template <Reducer<Value> Func>
    Value reduce(Func f, const Value& start_value) const;



    class TreeIterator{
    private:
        struct Frame{
            Node* node;
            int step;
        };
        std::stack<Frame> path;
        std::string order;
        Node* current = nullptr;
        Node* start = nullptr;
        bool started = false;
        void advance();
    public:
        TreeIterator(Node* root, const std::string& order = "LKP");
        bool HasNext() const;
        Value GetCurrentItem() const;
        Key GetCurrentKey() const;
        bool Next();

        Value operator*() const;
        TreeIterator& operator++();
        bool operator!=(const TreeIterator& other) const;

        bool MoveNext();
        Value Current() const;
        void Reset();
    };

    TreeIterator GetIterator(const std::string& order = "LKP") const;
    TreeIterator GetEnumerator(const std::string& order = "LKP") const;
    TreeIterator begin() const;
    TreeIterator end() const;

    class Traversal{
    private:
        Node* root;
        std::string order;
    public:
        Traversal(Node* root, const std::string& order);
        TreeIterator begin() const;
        TreeIterator end() const;
    };

    Traversal traversal(const std::string& order) const;

};


template <IEnumerator E>
class Enumerable{
private:
    E enumerator;
public:
    Enumerable(const E& enumerator);
    E GetEnumerator() const;
};



#include "impl/avltree.tpp"
