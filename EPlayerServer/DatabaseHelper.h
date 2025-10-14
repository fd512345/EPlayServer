#pragma once  // 防止头文件被重复包含
#include "Public.h"  // 包含公共定义头文件
#include <map>       // 包含map容器头文件
#include <list>      // 包含list容器头文件
#include <memory>    // 包含智能指针相关头文件
#include <vector>    // 包含vector容器头文件

class _Table_;  // 前向声明_Table_类
using PTable = std::shared_ptr<_Table_>;  // 定义_Table_类的智能指针别名PTable

using KeyValue = std::map<Buffer, Buffer>;  // 定义键值对映射类型别名，用于存储连接参数等
using Result = std::list<PTable>;  // 定义查询结果类型别名，存储查询返回的表数据列表

// 数据库客户端基类，定义数据库操作的接口
class CDatabaseClient
{
public:
	CDatabaseClient(const CDatabaseClient&) = delete;  // 禁用拷贝构造函数
	CDatabaseClient& operator=(const CDatabaseClient&) = delete;  // 禁用赋值运算符
public:
	CDatabaseClient() {}  // 构造函数
	virtual ~CDatabaseClient() {}  // 虚析构函数，确保子类正确析构
public:
	// 功能：连接数据库，参数为键值对形式的连接信息（如主机、用户名、密码等）
	virtual int Connect(const KeyValue& args) = 0;
	// 功能：执行SQL语句（无返回结果的操作，如插入、删除等）
	virtual int Exec(const Buffer& sql) = 0;
	// 功能：执行SQL查询语句，将结果存储到result中，table用于指定表结构
	virtual int Exec(const Buffer& sql, Result& result, const _Table_& table) = 0;
	// 功能：开始事务
	virtual int StartTransaction() = 0;
	// 功能：提交事务
	virtual int CommitTransaction() = 0;
	// 功能：回滚事务
	virtual int RollbackTransaction() = 0;
	// 功能：关闭数据库连接
	virtual int Close() = 0;
	// 功能：判断是否已连接到数据库
	virtual bool IsConnected() = 0;
};

// 表和字段相关的基类和定义
class _Field_;  // 前向声明_Field_类
using PField = std::shared_ptr<_Field_>;  // 定义_Field_类的智能指针别名PField
using FieldArray = std::vector<PField>;  // 定义字段数组类型别名，存储表的字段定义
using FieldMap = std::map<Buffer, PField>;  // 定义字段映射类型别名，通过字段名快速查找字段


// 表基类，定义表结构和SQL操作的接口
class _Table_ {
public:
	_Table_() {}  // 构造函数
	virtual ~_Table_() {}  // 虚析构函数
	// 功能：生成创建表的SQL语句
	virtual Buffer Create() = 0;
	// 功能：生成删除表的SQL语句
	virtual Buffer Drop() = 0;
	// 功能：生成插入数据的SQL语句，参数为包含插入值的表对象
	virtual Buffer Insert(const _Table_& values) = 0;
	// 功能：生成删除数据的SQL语句，参数为包含删除条件的表对象
	virtual Buffer Delete(const _Table_& values) = 0;
	// 功能：生成修改数据的SQL语句，参数为包含修改值和条件的表对象
	virtual Buffer Modify(const _Table_& values) = 0;
	// 功能：生成查询数据的SQL语句，参数为查询条件（默认为空）
	virtual Buffer Query(const Buffer& condition = "") = 0;
	// 功能：复制当前表对象，返回新的智能指针
	virtual PTable Copy()const = 0;
	// 功能：清除字段的使用标记（如条件标记等）
	virtual void ClearFieldUsed() = 0;
public:
	// 功能：重载转换运算符，返回表名的Buffer表示
	virtual operator const Buffer() const = 0;
public:
	Buffer Database;  // 数据库名称
	Buffer Name;      // 表名称
	FieldArray FieldDefine;  // 字段定义数组（存储表的所有字段）
	FieldMap Fields;  // 字段映射表（通过字段名映射到字段对象）
};

// 字段条件枚举：用于标记字段在SQL操作中的作用
enum {
	SQL_INSERT = 1,   // 插入操作中使用的字段
	SQL_MODIFY = 2,   // 修改操作中使用的字段
	SQL_CONDITION = 4 // 查询/删除条件中使用的字段
};

// 字段属性枚举：用于定义字段的约束条件
enum {
	NONE = 0,          // 无属性
	NOT_NULL = 1,      // 非空约束
	DEFAULT = 2,       // 默认值约束
	UNIQUE = 4,        // 唯一约束
	PRIMARY_KEY = 8,   // 主键约束
	CHECK = 16,        // 检查约束
	AUTOINCREMENT = 32 // 自增约束
};

// 字段数据类型枚举
using SqlType = enum {
	TYPE_NULL = 0,     // 空类型
	TYPE_BOOL = 1,     // 布尔类型
	TYPE_INT = 2,      // 整数类型
	TYPE_DATETIME = 4, // 日期时间类型
	TYPE_REAL = 8,     // 实数类型（浮点数）
	TYPE_VARCHAR = 16, // 可变长度字符串类型
	TYPE_TEXT = 32,    // 文本类型
	TYPE_BLOB = 64     // 二进制大对象类型
};

// 字段基类，定义字段的属性和操作接口
class _Field_
{
public:
	_Field_() {}  // 构造函数
	// 拷贝构造函数：复制字段的属性和值
	_Field_(const _Field_& field) {
		Name = field.Name;      // 复制字段名
		Type = field.Type;      // 复制字段类型
		Attr = field.Attr;      // 复制字段属性
		Default = field.Default;// 复制默认值
		Check = field.Check;    // 复制检查约束
	}
	// 赋值运算符重载：复制字段的属性和值
	virtual _Field_& operator=(const _Field_& field) {
		if (this != &field) {  // 避免自赋值
			Name = field.Name;
			Type = field.Type;
			Attr = field.Attr;
			Default = field.Default;
			Check = field.Check;
		}
		return *this;
	}
	virtual ~_Field_() {}  // 虚析构函数
public:
	// 功能：生成创建字段的SQL语句（用于表创建）
	virtual Buffer Create() = 0;
	// 功能：从字符串加载字段值
	virtual void LoadFromStr(const Buffer& str) = 0;
	// 功能：生成字段的等于条件表达式（如"field = value"）
	virtual Buffer toEqualExp() const = 0;
	// 功能：将字段值转换为SQL语句中的字符串形式
	virtual Buffer toSqlStr() const = 0;
	// 功能：重载转换运算符，返回字段名的Buffer表示
	virtual operator const Buffer() const = 0;
public:
	Buffer Name;    // 字段名
	Buffer Type;    // 字段类型（数据库特定类型字符串）
	Buffer Size;    // 字段大小（如VARCHAR(20)中的20）
	unsigned Attr;  // 字段属性（结合上面的属性枚举使用）
	Buffer Default; // 默认值
	Buffer Check;   // 检查约束条件
public:
	unsigned Condition;  // 字段条件（结合上面的条件枚举使用）
	// 字段值的联合体：存储不同类型的字段值
	union {
		bool Bool;       // 布尔值
		int Integer;     // 整数值
		double Double;   // 浮点数值
		Buffer* String;  // 字符串值（通过指针指向Buffer对象）
	}Value;
	int nType;  // 字段数据类型（对应SqlType枚举）
};