#pragma once

#include <type_traits>

template <class FunctionType>
class Delegate {
    static_assert(false, "Invalid template parameters provided to Delegate");
};

template <class FunctionType>
using DelegateRef = const Delegate<FunctionType>&;

// Specify function with Delegate<FunctionType>
template <class ReturnType, class... Args>
class Delegate<ReturnType(Args...)> {
public:
    using FunctionType = ReturnType(Args...);

    template <class ClassType>
    using MemberFunctionType = ReturnType (ClassType::*)(Args...);

public:
    constexpr Delegate(
        FunctionType* function
    )
        : m_ObjectUnion(function) {}

    virtual ReturnType operator()(
        Args... args
    ) const {
        return (*m_ObjectUnion.m_function)(args...);
    }

protected:
    union ObjectUnion {
        FunctionType* m_function;
        void*         m_object;
    } m_ObjectUnion;

    constexpr Delegate()
        : m_ObjectUnion(nullptr) {}

    void SetObject(
        void* object
    ) {
        m_ObjectUnion.m_object = object;
    }
};

// Specify member function with Delegate<MemberFunctionType>
template <class ClassType, class ReturnType, class... Args>
class Delegate<ReturnType (ClassType::*)(Args...)> : public Delegate<ReturnType(Args...)> {
public:
    using BaseDelegate       = Delegate<ReturnType(Args...)>;
    using MemberFunctionType = ReturnType (ClassType::*)(Args...);

public:
    constexpr Delegate(
        ClassType* object, MemberFunctionType function
    ) {
        BaseDelegate::SetObject(object);
        m_MemberFunction = function;
    }

    virtual ReturnType operator()(
        Args... args
    ) const override {
        return static_cast<ClassType*>(BaseDelegate::m_ObjectUnion.m_object)
            ->m_MemberFunction(args...);
    }

protected:
    MemberFunctionType m_MemberFunction;
};

// Pass the function pointer directly through the template
template <auto Method, class FunctionType = decltype(Method)>
class InvokerDelegate;

// InvokerDelegate for instance method
template <class ClassType, auto Method, class ReturnType, class... Args>
class InvokerDelegate<Method, ReturnType (ClassType::*)(Args...)>
    : public Delegate<ReturnType(Args...)> {
public:
    using BaseDelegate = Delegate<ReturnType(Args...)>;
    using IsConst      = std::bool_constant<false>;

    constexpr InvokerDelegate(
        ClassType* object
    ) {
        BaseDelegate::SetObject(object);
    }

    virtual ReturnType operator()(
        Args... args
    ) const override {
        return (BaseDelegate::m_ObjectUnion.m_object->*Method)(args...);
    }
};

// InvokerDelegate for const instance method
template <class ClassType, auto Method, class ReturnType, class... Args>
class InvokerDelegate<Method, ReturnType (ClassType::*)(Args...) const>
    : public Delegate<ReturnType(Args...)> {
public:
    using BaseDelegate = Delegate<ReturnType(Args...)>;
    using IsConst      = std::bool_constant<true>;

    constexpr InvokerDelegate(
        const ClassType* object
    ) {
        BaseDelegate::SetObject(const_cast<ClassType*>(object));
    }

    virtual ReturnType operator()(
        Args... args
    ) const override {
        return (static_cast<ClassType*>(BaseDelegate::m_ObjectUnion.m_object)->*Method)(args...);
    }
};

// InvokerDelegate for static method
template <const auto Method, class ReturnType, class... Args>
class InvokerDelegate<Method, ReturnType(Args...)> : public Delegate<ReturnType(Args...)> {
public:
    constexpr InvokerDelegate() = default;

    constexpr InvokerDelegate(
        const void*
    ) {}

    virtual ReturnType operator()(
        Args... args
    ) const override {
        return Method(args...);
    }
};

// LambdaDelegate; supports template parameter deduction
template <class Callable>
class LambdaDelegate : public InvokerDelegate<&Callable::operator()> {
public:
    using FunctionType     = decltype(&Callable::operator());
    using Invoker          = InvokerDelegate<&Callable::operator()>;
    using IsMemberFunction = std::is_member_function_pointer<FunctionType>;

    constexpr LambdaDelegate()
        requires(!IsMemberFunction::value)
    = default;

    [[gnu::always_inline]]
    constexpr LambdaDelegate(
        const Callable& object
    )
        requires(IsMemberFunction::value && Invoker::IsConst::value)
        : Invoker(&object) {}

    [[gnu::always_inline]]
    constexpr LambdaDelegate(
        Callable& object
    )
        requires(IsMemberFunction::value && !Invoker::IsConst::value)
        : Invoker(&object) {}

    [[gnu::always_inline]]
    constexpr LambdaDelegate(
        Callable&& object
    )
        requires(IsMemberFunction::value && !Invoker::IsConst::value)
        : Invoker(&object) {}
};
