#pragma once  // 防止头文件重复包含
#include "Public.h"  // 包含公共头文件
#include "DatabaseHelper.h"  // 包含数据库助手类头文件，提供数据库操作基础接口
#include "sqlite3/sqlite3.h"  // 包含SQLite3库头文件，提供SQLite相关函数和类型定义

// SQLite3数据库客户端类，继承自数据库客户端基类CDatabaseClient
class CSqlite3Client
	:public CDatabaseClient
{
public:
	CSqlite3Client(const CSqlite3Client&) = delete;  // 禁用拷贝构造函数
	CSqlite3Client& operator=(const CSqlite3Client&) = delete;  // 禁用赋值运算符
public:
	CSqlite3Client() {  // 构造函数
		m_db = NULL;  // 初始化数据库连接句柄为NULL
		m_stmt = NULL;  // 初始化SQL语句句柄为NULL
	}
	virtual ~CSqlite3Client() {  // 析构函数
		Close();  // 关闭数据库连接
	}
public:
	// 功能：连接数据库，参数为连接所需的键值对（如数据库路径等）
	virtual int Connect(const KeyValue& args);
	// 功能：执行SQL语句（无返回结果集）
	virtual int Exec(const Buffer& sql);
	// 功能：执行SQL语句并将结果存入result，table用于定义结果集结构
	virtual int Exec(const Buffer& sql, Result& result, const _Table_& table);
	// 功能：开始数据库事务
	virtual int StartTransaction();
	// 功能：提交数据库事务
	virtual int CommitTransaction();
	// 功能：回滚数据库事务
	virtual int RollbackTransaction();
	// 功能：关闭数据库连接
	virtual int Close();
	// 功能：判断是否已连接数据库，返回true表示已连接，false表示未连接
	virtual bool IsConnected();
private:
	// 功能：SQLite执行回调函数（静态成员，用于适配SQLite的回调接口）
	static int ExecCallback(void* arg, int count, char** names, char** values);
	// 功能：处理执行结果的回调函数，将结果存入result并根据table解析
	int ExecCallback(Result& result, const _Table_& table, int count, char** names, char** values);
private:
	sqlite3_stmt* m_stmt;  // SQLite语句句柄
	sqlite3* m_db;  // SQLite数据库连接句柄
private:
	// 执行参数类，用于回调函数中传递必要参数
	class ExecParam {
	public:
		// 构造函数，初始化参数：数据库客户端对象、结果集、表结构
		ExecParam(CSqlite3Client* obj, Result& result, const _Table_& table)
			:obj(obj), result(result), table(table)
		{
		}
		CSqlite3Client* obj;  // 数据库客户端对象指针
		Result& result;  // 结果集引用
		const _Table_& table;  // 表结构引用
	};
};

// SQLite表类，继承自表基类_Table_
class _sqlite3_table_ :
	public _Table_
{
public:
	_sqlite3_table_() :_Table_() {}  // 构造函数
	_sqlite3_table_(const _sqlite3_table_& table);  // 拷贝构造函数
	virtual ~_sqlite3_table_();  // 析构函数
	// 功能：生成创建表的SQL语句
	virtual Buffer Create();
	// 功能：生成删除表的SQL语句
	virtual Buffer Drop();
	// 功能：生成插入数据的SQL语句（待实现：需要处理特殊情况）
	virtual Buffer Insert(const _Table_& values);
	// 功能：生成删除数据的SQL语句
	virtual Buffer Delete(const _Table_& values);
	// 功能：生成修改数据的SQL语句（待实现：需要处理特殊情况）
	virtual Buffer Modify(const _Table_& values);
	// 功能：生成查询数据的SQL语句，condition为查询条件（默认为空）
	virtual Buffer Query(const Buffer& condition = "");
	// 功能：创建当前表对象的拷贝，返回智能指针
	virtual PTable Copy()const;
	// 功能：清除字段的使用标记
	virtual void ClearFieldUsed();
public:
	// 功能：重载转换运算符，返回表的完整信息（以Buffer形式）
	virtual operator const Buffer() const;
};

// SQLite字段类，继承自字段基类_Field_
class _sqlite3_field_ :
	public _Field_
{
public:
	_sqlite3_field_();  // 构造函数
	// 构造函数，初始化字段的类型、名称、属性、数据类型、大小、默认值、检查约束
	_sqlite3_field_(
		int ntype,
		const Buffer& name,
		unsigned attr,
		const Buffer& type,
		const Buffer& size,
		const Buffer& default_,
		const Buffer& check
	);
	_sqlite3_field_(const _sqlite3_field_& field);  // 拷贝构造函数
	virtual ~_sqlite3_field_();  // 析构函数
	// 功能：生成创建字段的SQL语句片段
	virtual Buffer Create();
	// 功能：从字符串加载字段信息
	virtual void LoadFromStr(const Buffer& str);
	// 功能：生成字段的等于条件表达式（用于WHERE子句）
	virtual Buffer toEqualExp() const;
	// 功能：生成字段的SQL字符串表示
	virtual Buffer toSqlStr() const;
	// 功能：重载转换运算符，返回字段的完整信息（以Buffer形式）
	virtual operator const Buffer() const;
private:
	// 功能：将字符串转换为十六进制表示
	Buffer Str2Hex(const Buffer& data) const;
};

// 宏：声明表类，继承自base，实现Copy方法并初始化表名
#define DECLARE_TABLE_CLASS(name, base) class name:public base { \
public: \
virtual PTable Copy() const {return PTable(new name(*this));} \
name():base(){Name=#name;

// 宏：声明表字段，初始化字段信息并添加到字段定义和字段映射中
#define DECLARE_FIELD(ntype,name,attr,type,size,default_,check) \
{PField field(new _sqlite3_field_(ntype, #name, attr, type, size, default_, check));FieldDefine.push_back(field);Fields[#name] = field; }

// 宏：结束表类声明
#define DECLARE_TABLE_CLASS_EDN() }};