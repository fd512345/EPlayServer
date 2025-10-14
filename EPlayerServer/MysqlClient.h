#pragma once  // 防止头文件重复包含
#pragma once  // 重复的防止头文件重复包含指令（可能为冗余）
#include "Public.h"  // 包含公共头文件
#include "DatabaseHelper.h"  // 包含数据库辅助类头文件
#include <mysql/mysql.h>  // 包含MySQL客户端库头文件

class CMysqlClient
	:public CDatabaseClient  // 继承自数据库客户端基类CDatabaseClient
{
public:
	CMysqlClient(const CMysqlClient&) = delete;  // 禁用拷贝构造函数
	CMysqlClient& operator=(const CMysqlClient&) = delete;  // 禁用赋值运算符
public:
	CMysqlClient() {  // 构造函数
		bzero(&m_db, sizeof(m_db));  // 初始化MySQL结构体为0
		m_bInit = false;  // 初始化连接状态为未连接
	}
	virtual ~CMysqlClient() {  // 析构函数
		Close();  // 关闭数据库连接
	}
public:
	// 功能：根据传入的键值对参数连接到MySQL数据库
	virtual int Connect(const KeyValue& args);
	// 功能：执行无返回结果的SQL语句（如INSERT、UPDATE、DELETE等）
	virtual int Exec(const Buffer& sql);
	// 功能：执行带返回结果的SQL语句，将结果存入result，并结合table处理字段映射
	virtual int Exec(const Buffer& sql, Result& result, const _Table_& table);
	// 功能：开启数据库事务
	virtual int StartTransaction();
	// 功能：提交当前数据库事务
	virtual int CommitTransaction();
	// 功能：回滚当前数据库事务
	virtual int RollbackTransaction();
	// 功能：关闭数据库连接并释放资源
	virtual int Close();
	// 功能：判断当前是否处于连接状态，返回true表示已连接，false表示未连接
	virtual bool IsConnected();
private:
	MYSQL m_db;  // MySQL连接句柄
	bool m_bInit;  // 连接状态标识，false表示未初始化，true表示已连接
private:
	class ExecParam {  // 用于执行SQL时传递参数的内部类
	public:
		// 构造函数，初始化参数：当前CMysqlClient对象、结果集引用、表结构引用
		ExecParam(CMysqlClient* obj, Result& result, const _Table_& table)
			:obj(obj), result(result), table(table)
		{
		}
		CMysqlClient* obj;  // 指向CMysqlClient对象的指针
		Result& result;  // 结果集引用
		const _Table_& table;  // 表结构引用
	};
};

class _mysql_table_ :
	public _Table_  // 继承自表结构基类_Table_
{
public:
	_mysql_table_() :_Table_() {}  // 构造函数，调用基类构造函数
	_mysql_table_(const _mysql_table_& table);  // 拷贝构造函数
	virtual ~_mysql_table_();  // 析构函数
	// 功能：生成创建表的SQL语句
	virtual Buffer Create();
	// 功能：生成删除表的SQL语句
	virtual Buffer Drop();
	// 功能：生成插入数据的SQL语句（待完善字段映射）
	virtual Buffer Insert(const _Table_& values);
	// 功能：生成删除数据的SQL语句
	virtual Buffer Delete(const _Table_& values);
	// 功能：生成修改数据的SQL语句（待完善字段映射）
	virtual Buffer Modify(const _Table_& values);
	// 功能：生成查询数据的SQL语句，可带查询条件
	virtual Buffer Query(const Buffer& condition = "");
	// 功能：创建当前表结构的副本并返回
	virtual PTable Copy()const;
	// 功能：清除字段的使用标记
	virtual void ClearFieldUsed();
public:
	// 功能：重载转换运算符，返回表名的Buffer表示
	virtual operator const Buffer() const;
};

class _mysql_field_ :
	public _Field_  // 继承自字段基类_Field_
{
public:
	_mysql_field_();  // 构造函数
	// 构造函数，初始化字段类型、名称、属性、数据类型、大小、默认值、检查条件
	_mysql_field_(
		int ntype,
		const Buffer& name,
		unsigned attr,
		const Buffer& type,
		const Buffer& size,
		const Buffer& default_,
		const Buffer& check
	);
	_mysql_field_(const _mysql_field_& field);  // 拷贝构造函数
	virtual ~_mysql_field_();  // 析构函数
	// 功能：生成创建字段的SQL语句片段
	virtual Buffer Create();
	// 功能：从字符串加载字段信息
	virtual void LoadFromStr(const Buffer& str);
	// 功能：生成用于WHERE条件的等于表达式（如"name = 'value'"）
	virtual Buffer toEqualExp() const;
	// 功能：生成字段值的SQL字符串表示（处理特殊字符转义等）
	virtual Buffer toSqlStr() const;
	// 功能：重载转换运算符，返回字段名的Buffer表示
	virtual operator const Buffer() const;
private:
	// 功能：将Buffer数据转换为十六进制字符串表示
	Buffer Str2Hex(const Buffer& data) const;

};

// 宏：声明表类，继承自base，实现Copy方法并初始化表名
#define DECLARE_TABLE_CLASS(name, base) class name:public base { \
public: \
virtual PTable Copy() const {return PTable(new name(*this));} \
name():base(){Name=#name;

// 宏：声明MySQL字段，创建_mysql_field_对象并添加到字段定义和映射中
#define DECLARE_MYSQL_FIELD(ntype,name,attr,type,size,default_,check) \
{PField field(new _mysql_field_(ntype, #name, attr, type, size, default_, check));FieldDefine.push_back(field);Fields[#name] = field; }

// 宏：结束表类声明
#define DECLARE_TABLE_CLASS_EDN() }};