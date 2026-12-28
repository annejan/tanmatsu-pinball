// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

// go2cpp translates a Go package to C++17, for the part of the language that
// the tables of pinball-illusions-native are written in. It takes the types
// from Go's own checker, so each sum gets the width that it has in Go. The
// types of the other packages, and what is in -skip, are written by hand
// (components/illusions/go.h, cpu.h).
//
//	go2cpp -dir <package> -ns <namespace> -out <folder> -name <header> \
//	       -files a,b,c -skip func,Type.method -pure d8,d16
//
// It says where C++ does not fix the order of two calls and Go does: look at
// those places.
package main

import (
	"bytes"
	"flag"
	"fmt"
	"go/ast"
	"go/constant"
	"go/importer"
	"go/parser"
	"go/token"
	"go/types"
	"os"
	"path/filepath"
	"sort"
	"strings"
)

type set map[string]bool

func newSet(s string) set {
	r := set{}
	for _, x := range strings.Split(s, ",") {
		if x != "" {
			r[x] = true
		}
	}
	return r
}

type tr struct {
	fset       *token.FileSet
	info       *types.Info
	pkg        *types.Package
	skip       set
	pure       set
	drop       set
	records    set // structs that have no name in Go
	recordText string
	members    set // names of fields and methods, which hide those of the package
	out        *bytes.Buffer
	indent     int
	temps      int
	results    *types.Tuple
	named      bool
	breaks     []string // label to leave a switch with, "" for a loop
	used       set
	written    map[types.Object]bool // constants
	ptrs       map[types.Object]bool
	capture    string // what a closure takes of the variables around it
}

var keywords = newSet("new,delete,register,default,union,double,float,short,long,and,or,not,xor,this,template,operator,signed,unsigned,class,private,public,protected,typename,virtual,char,int,volatile,static,auto,inline,friend,try,catch,throw,namespace,using,explicit,export,asm,enum,do,while,sizeof,bool,void,near,far")

func name(s string) string {
	if keywords[s] {
		return s + "_"
	}
	return s
}

func (t *tr) at(n ast.Node) string {
	p := t.fset.Position(n.Pos())
	return fmt.Sprintf("%s:%d", filepath.Base(p.Filename), p.Line)
}

func (t *tr) fail(n ast.Node, f string, a ...any) string {
	fmt.Fprintf(os.Stderr, "%s: cannot translate: %s\n", t.at(n), fmt.Sprintf(f, a...))
	return "/* ?? */"
}

func (t *tr) line(f string, a ...any) {
	fmt.Fprintf(t.out, "%s%s\n", strings.Repeat("    ", t.indent), fmt.Sprintf(f, a...))
}

func (t *tr) temp(p string) string { t.temps++; return fmt.Sprintf("%s_%d", p, t.temps) }

func typeName(s string) string { return strings.ToUpper(s[:1]) + s[1:] }

func (t *tr) typ(x types.Type) string {
	switch x := x.(type) {
	case *types.Alias:
		return t.typ(types.Unalias(x))
	case *types.Basic:
		switch x.Kind() {
		case types.Bool, types.UntypedBool:
			return "bool"
		case types.Int, types.UntypedInt, types.UntypedRune:
			return "int"
		case types.Uint8:
			return "uint8_t"
		case types.Int32:
			return "int32_t"
		case types.Int8, types.Int16, types.Int64, types.Uint16, types.Uint32, types.Uint64:
			return x.Name() + "_t"
		case types.Uint:
			return "uint32_t"
		case types.String, types.UntypedString:
			return "Slice<uint8_t>"
		case types.Float64:
			return "float"
		}
	case *types.Named:
		if x.Obj().Pkg() == nil {
			return x.Obj().Name()
		}
		if n := typeName(x.Obj().Name()); !t.members[n] {
			return n
		} else {
			return t.pkg.Name() + "::" + n
		}
	case *types.Pointer:
		return t.typ(x.Elem()) + "*"
	case *types.Slice:
		if escapes(x.Elem()) {
			return "std::vector<" + t.typ(x.Elem()) + ">"
		}
		return "Slice<" + t.typ(x.Elem()) + ">"
	case *types.Array:
		return fmt.Sprintf("Array<%s, %d>", t.typ(x.Elem()), x.Len())
	case *types.Signature:
		var p []string
		for i := 0; i < x.Params().Len(); i++ {
			p = append(p, t.typ(x.Params().At(i).Type()))
		}
		return "std::function<" + t.result(x.Results()) + "(" + strings.Join(p, ", ") + ")>"
	case *types.Map:
		return "go::Map<" + t.typ(x.Key()) + ", " + t.typ(x.Elem()) + ">"
	case *types.Struct: // without a name: one from its fields
		var f []string
		n := "Of"
		for i := 0; i < x.NumFields(); i++ {
			f = append(f, "    "+t.typ(x.Field(i).Type())+" "+name(x.Field(i).Name())+";\n")
			n += typeName(x.Field(i).Name())
		}
		if !t.records[n] {
			t.records[n] = true
			t.recordText += "struct " + n + " {\n" + strings.Join(f, "") + "};\n\n"
		}
		return n
	}
	return fmt.Sprintf("/* ?? %s */", x)
}

func (t *tr) result(r *types.Tuple) string {
	switch r.Len() {
	case 0:
		return "void"
	case 1:
		return t.typ(r.At(0).Type())
	}
	var p []string
	for i := 0; i < r.Len(); i++ {
		p = append(p, t.typ(r.At(i).Type()))
	}
	return "std::tuple<" + strings.Join(p, ", ") + ">"
}

func (t *tr) typeOf(e ast.Expr) types.Type { return t.info.Types[e].Type }

func isInt(x types.Type) (*types.Basic, bool) {
	b, ok := x.Underlying().(*types.Basic)
	return b, ok && b.Info()&types.IsInteger != 0
}

func narrow(x types.Type) bool {
	b, ok := isInt(x)
	if !ok {
		return false
	}
	switch b.Kind() {
	case types.Int8, types.Int16, types.Uint8, types.Uint16:
		return true
	}
	return false
}

func number(v constant.Value) string {
	v = constant.ToInt(v)
	if n, ok := constant.Int64Val(v); ok {
		switch {
		case n > 0xFFFFFFFF || n < -0x80000000:
			return fmt.Sprintf("%dLL", n)
		case n > 0x7FFFFFFF:
			return fmt.Sprintf("0x%Xu", n)
		}
		return fmt.Sprint(n)
	}
	n, _ := constant.Uint64Val(v)
	return fmt.Sprintf("0x%XuLL", n)
}

// plain tells whether C++ gives a constant expression the same value: all of
// it stays below 2^31 and is not negative.
func (t *tr) plain(e ast.Expr) bool {
	ok := true
	ast.Inspect(e, func(n ast.Node) bool {
		switch x := n.(type) {
		case *ast.CallExpr:
			ok = false
		case *ast.UnaryExpr:
			if x.Op != token.SUB {
				ok = false
			}
		case *ast.BinaryExpr:
			if x.Op == token.AND_NOT {
				ok = false
			}
		}
		if x, is := n.(ast.Expr); is {
			if v := t.info.Types[x].Value; v != nil && v.Kind() == constant.Int {
				if i, exact := constant.Int64Val(v); !exact || i > 0x7FFFFFFF || i < -0x7FFFFFFF {
					ok = false
				}
			} else if v != nil && v.Kind() != constant.Int && v.Kind() != constant.String {
				ok = false
			}
		}
		return ok
	})
	return ok
}

func quote(s string) string {
	var b strings.Builder
	b.WriteByte('"')
	for i := 0; i < len(s); i++ {
		switch c := s[i]; {
		case c == '"' || c == '\\':
			b.WriteByte('\\')
			b.WriteByte(c)
		case c < 32 || c > 126:
			fmt.Fprintf(&b, "\\%03o", c)
		default:
			b.WriteByte(c)
		}
	}
	b.WriteByte('"')
	return b.String()
}

func (t *tr) paren(e ast.Expr) string {
	s := t.expr(e)
	switch ast.Unparen(e).(type) {
	case *ast.BinaryExpr, *ast.StarExpr, *ast.UnaryExpr:
		if strings.HasPrefix(s, "(") && matched(s) {
			return s
		}
		if i := strings.IndexByte(s, '('); i > 0 && isWord(s[:i]) && matched(s[i:]) {
			return s
		}
		return "(" + s + ")"
	}
	return s
}

func isWord(s string) bool {
	for _, c := range s {
		if !(c == '_' || c == '<' || c == '>' || c >= '0' && c <= '9' || c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z') {
			return false
		}
	}
	return true
}

// matched tells whether the bracket that s begins with ends at its end.
func matched(s string) bool {
	n := 0
	for i := 0; i < len(s); i++ {
		switch s[i] {
		case '\'', '"':
			return false
		case '(':
			n++
		case ')':
			if n--; n == 0 {
				return i == len(s)-1
			}
		}
	}
	return false
}

// calls counts the parts of an expression that call something that may
// change or depend on more than its arguments.
func (t *tr) calls(e ast.Expr) bool {
	found := false
	ast.Inspect(e, func(n ast.Node) bool {
		if _, ok := n.(*ast.FuncLit); ok {
			return false
		}
		c, ok := n.(*ast.CallExpr)
		if !ok || t.info.Types[c.Fun].IsType() || t.info.Types[c.Fun].IsBuiltin() {
			return true
		}
		called := ""
		switch f := ast.Unparen(c.Fun).(type) {
		case *ast.Ident:
			called = f.Name
		case *ast.SelectorExpr:
			called = f.Sel.Name
		}
		if !t.pure[called] {
			found = true
		}
		return true
	})
	return found
}

func (t *tr) order(n ast.Node, parts ...ast.Expr) {
	count := 0
	for _, p := range parts {
		if t.calls(p) {
			count++
		}
	}
	if count > 1 {
		fmt.Fprintf(os.Stderr, "%s: ORDER of calls\n", t.at(n))
	}
}

func (t *tr) expr(e ast.Expr) string {
	tv := t.info.Types[e]
	if tv.Value != nil {
		switch x := e.(type) {
		case *ast.Ident, *ast.SelectorExpr:
		case *ast.ParenExpr:
			return t.paren(x.X)
		case *ast.BasicLit:
			if x.Kind == token.STRING {
				return "go::text(" + quote(constant.StringVal(tv.Value)) + ")"
			}
			if x.Kind == token.CHAR && len(x.Value) == 3 {
				return x.Value
			}
			if x.Kind == token.INT && t.plain(x) && !strings.Contains(x.Value, "_") && !strings.HasPrefix(x.Value, "0o") {
				return x.Value
			}
			return number(tv.Value)
		default:
			if tv.Value.Kind() == constant.Bool {
				break
			}
			if tv.Value.Kind() == constant.String {
				return "go::text(" + quote(constant.StringVal(tv.Value)) + ")"
			}
			if !t.plain(e) {
				return t.typ(tv.Type) + "(" + number(tv.Value) + ")"
			}
			if b, ok := e.(*ast.BinaryExpr); ok {
				return t.paren(b.X) + " " + b.Op.String() + " " + t.paren(b.Y)
			}
		}
	}
	switch x := e.(type) {
	case *ast.ParenExpr:
		s := t.expr(x.X)
		if strings.HasPrefix(s, "(") && matched(s) {
			return s
		}
		return "(" + s + ")"
	case *ast.Ident:
		if x.Name == "nil" {
			return "nullptr"
		}
		if o := t.info.Uses[x]; o != nil && o.Parent() == t.pkg.Scope() && t.members[x.Name] {
			return t.pkg.Name() + "::" + name(x.Name)
		}
		return name(x.Name)
	case *ast.BasicLit:
		return number(tv.Value)
	case *ast.UnaryExpr:
		switch x.Op {
		case token.AND:
			return "&" + t.paren(x.X)
		case token.NOT:
			return "!" + t.paren(x.X)
		case token.SUB, token.XOR:
			op := map[token.Token]string{token.SUB: "-", token.XOR: "~"}[x.Op]
			return t.typ(tv.Type) + "(" + op + t.paren(x.X) + ")"
		}
	case *ast.BinaryExpr:
		if x.Op != token.LAND && x.Op != token.LOR {
			t.order(x, x.X, x.Y)
		}
		return t.binary(x)
	case *ast.StarExpr:
		return "*" + t.paren(x.X)
	case *ast.SelectorExpr:
		return t.selector(x)
	case *ast.IndexExpr:
		return t.paren(x.X) + "[" + t.expr(x.Index) + "]"
	case *ast.SliceExpr:
		return t.slice(x)
	case *ast.CallExpr:
		return t.call(x)
	case *ast.CompositeLit:
		return t.literal(x, x.Type != nil)
	case *ast.FuncLit:
		return t.closure(x)
	}
	return t.fail(e, "%T", e)
}

func (t *tr) binary(x *ast.BinaryExpr) string {
	a, b := t.paren(x.X), t.paren(x.Y)
	r := t.typeOf(x)
	switch x.Op {
	case token.EQL, token.NEQ:
		if n, ok := ast.Unparen(x.Y).(*ast.Ident); ok && n.Name == "nil" {
			if _, s := t.typeOf(x.X).Underlying().(*types.Slice); s {
				a += ".p"
			}
		}
		if bt, ok := t.typeOf(x.X).Underlying().(*types.Basic); ok && bt.Info()&types.IsString != 0 {
			if x.Op == token.EQL {
				return "go::same(" + a + ", " + b + ")"
			}
			return "!go::same(" + a + ", " + b + ")"
		}
		return a + " " + x.Op.String() + " " + b
	case token.LSS, token.GTR, token.LEQ, token.GEQ, token.LAND, token.LOR:
		return a + " " + x.Op.String() + " " + b
	case token.SHL, token.SHR:
		if v := t.info.Types[x.Y].Value; v == nil {
			return map[token.Token]string{token.SHL: "go::shl", token.SHR: "go::shr"}[x.Op] + "<" + t.typ(r) + ">(" + t.expr(x.X) + ", " + t.expr(x.Y) + ")"
		}
	}
	op := x.Op.String()
	if x.Op == token.AND_NOT {
		op, b = "&", "~"+b
	}
	s := a + " " + op + " " + b
	if narrow(r) || t.info.Types[x.X].Value != nil {
		return t.typ(r) + "(" + s + ")"
	}
	return s
}

func isPointer(x types.Type) bool { _, ok := x.Underlying().(*types.Pointer); return ok }

func (t *tr) arrow(x types.Type) string {
	if isPointer(x) {
		return "->"
	}
	return "."
}

// field is how C++ calls a field: an embedded one has the name of its type.
func field(f *types.Var) string {
	if f.Embedded() {
		return strings.ToLower(f.Name()[:1]) + f.Name()[1:] + "_"
	}
	return name(f.Name())
}

func (t *tr) selector(x *ast.SelectorExpr) string {
	sel := t.info.Selections[x]
	if sel == nil { // a package's
		return name(x.Sel.Name)
	}
	s, at := t.paren(x.X), sel.Recv()
	path := sel.Index()
	for _, i := range path[:len(path)-1] {
		u := at
		if p, ok := u.Underlying().(*types.Pointer); ok {
			u = p.Elem()
		}
		f := u.Underlying().(*types.Struct).Field(i)
		s += t.arrow(at) + field(f)
		at = f.Type()
	}
	n := name(x.Sel.Name)
	if v, ok := sel.Obj().(*types.Var); ok {
		n = field(v)
	}
	s += t.arrow(at) + n
	if sel.Kind() == types.MethodVal && !t.called(x) {
		sig := sel.Type().(*types.Signature)
		var p, a []string
		for i := 0; i < sig.Params().Len(); i++ {
			v := fmt.Sprintf("a%d", i)
			p = append(p, t.typ(sig.Params().At(i).Type())+" "+v)
			a = append(a, v)
		}
		return "[" + t.capture + "](" + strings.Join(p, ", ") + ") { return " + s + "(" + strings.Join(a, ", ") + "); }"
	}
	return s
}

func (t *tr) called(x ast.Expr) bool { return t.used["call"+t.at(x)+fmt.Sprint(x.Pos())] }

func (t *tr) slice(x *ast.SliceExpr) string {
	s := t.paren(x.X)
	if a, ok := t.typeOf(x.X).Underlying().(*types.Array); ok {
		_ = a
		s = "go::all(" + s + ")"
	} else if isPointer(t.typeOf(x.X)) {
		s = "go::all(*" + s + ")"
	}
	t.order(x, x.X, orNil(x.Low), orNil(x.High))
	switch {
	case x.Low == nil && x.High == nil:
		return s
	case x.High == nil:
		return s + ".from(" + t.expr(x.Low) + ")"
	case x.Low == nil:
		return s + ".sub(0, " + t.expr(x.High) + ")"
	}
	return s + ".sub(" + t.expr(x.Low) + ", " + t.expr(x.High) + ")"
}

func orNil(e ast.Expr) ast.Expr {
	if e == nil {
		return &ast.Ident{Name: "nil"}
	}
	return e
}

// value is e for a place of type to: a list as an argument has no type in C++.
func (t *tr) list(args []ast.Expr) string {
	var s []string
	for _, a := range args {
		s = append(s, t.expr(a))
	}
	return strings.Join(s, ", ")
}

func (t *tr) call(x *ast.CallExpr) string {
	f := t.info.Types[x.Fun]
	if f.IsType() {
		if b, ok := f.Type.Underlying().(*types.Basic); ok && b.Info()&types.IsString != 0 {
			return t.expr(x.Args[0]) // bytes are texts here
		}
		if _, ok := f.Type.Underlying().(*types.Slice); ok {
			return t.expr(x.Args[0])
		}
		return t.typ(f.Type) + "(" + t.expr(x.Args[0]) + ")"
	}
	if id, ok := ast.Unparen(x.Fun).(*ast.Ident); ok && f.IsBuiltin() {
		r := t.typeOf(x)
		switch id.Name {
		case "len":
			return "go::len(" + t.expr(x.Args[0]) + ")"
		case "min", "max":
			t.order(x, x.Args...)
			s := t.expr(x.Args[0])
			for _, a := range x.Args[1:] {
				s = fmt.Sprintf("go::%s<%s>(%s, %s)", id.Name, t.typ(r), s, t.expr(a))
			}
			return s
		case "copy":
			return "go::copy(" + t.list(x.Args) + ")"
		case "clear":
			return "go::clear(" + t.list(x.Args) + ")"
		case "append":
			t.order(x, x.Args...)
			if x.Ellipsis != token.NoPos {
				return "go::appendAll(" + t.list(x.Args) + ")"
			}
			s := t.expr(x.Args[0])
			for _, a := range x.Args[1:] {
				s = "go::append(" + s + ", " + t.expr(a) + ")"
			}
			return s
		case "make":
			return "go::make<" + t.typ(r.Underlying().(*types.Slice).Elem()) + ">(" + t.list(x.Args[1:]) + ")"
		case "panic":
			return "go::fatal(" + quote(t.at(x)) + ")"
		}
		return t.fail(x, "builtin %s", id.Name)
	}
	t.used["call"+t.at(x.Fun)+fmt.Sprint(x.Fun.Pos())] = true
	t.order(x, append([]ast.Expr{x.Fun}, x.Args...)...)
	sig := t.typeOf(x.Fun).Underlying().(*types.Signature)
	var a []string
	for i, arg := range x.Args {
		s := t.expr(arg)
		if i < sig.Params().Len() {
			if id, ok := arg.(*ast.Ident); ok && id.Name == "nil" {
				s = t.typ(sig.Params().At(i).Type()) + "{}"
			}
		}
		a = append(a, s)
	}
	return t.paren(x.Fun) + "(" + strings.Join(a, ", ") + ")"
}

func (t *tr) closure(x *ast.FuncLit) string {
	sig := t.typeOf(x).(*types.Signature)
	keep, results, named, indent, breaks := t.out, t.results, t.named, t.indent, t.breaks
	t.out, t.results, t.named, t.breaks = &bytes.Buffer{}, sig.Results(), false, nil
	t.indent++
	t.block(x.Body)
	body := t.out.String()
	t.out, t.results, t.named, t.indent, t.breaks = keep, results, named, indent, breaks
	r := ""
	if sig.Results().Len() > 0 {
		r = " -> " + t.result(sig.Results())
	}
	if strings.Count(body, "\n") == 1 {
		return "[" + t.capture + "](" + t.params(sig.Params()) + ")" + r + " { " + strings.TrimSpace(body) + " }"
	}
	return "[" + t.capture + "](" + t.params(sig.Params()) + ")" + r + " {\n" + body + strings.Repeat("    ", t.indent) + "}"
}

func (t *tr) params(p *types.Tuple) string {
	var s []string
	for i := 0; i < p.Len(); i++ {
		s = append(s, t.typ(p.At(i).Type())+" "+name(p.At(i).Name()))
	}
	return strings.Join(s, ", ")
}

func (t *tr) literal(x *ast.CompositeLit, typed bool) string {
	ty := t.typeOf(x)
	item := func(e ast.Expr) string {
		if c, ok := e.(*ast.CompositeLit); ok {
			return t.literal(c, true)
		}
		return t.expr(e)
	}
	u := ty.Underlying()
	if p, ok := u.(*types.Pointer); ok {
		u = p.Elem().Underlying()
	}
	t.order(x, x.Elts...)
	switch u := u.(type) {
	case *types.Struct:
		value := map[string]string{}
		var s []string
		for i, e := range x.Elts {
			if kv, ok := e.(*ast.KeyValueExpr); ok {
				value[kv.Key.(*ast.Ident).Name] = item(kv.Value)
			} else {
				value[u.Field(i).Name()] = item(e)
			}
		}
		for i := 0; i < u.NumFields() && len(value) > 0; i++ {
			v, ok := value[u.Field(i).Name()]
			if !ok {
				v = "{}"
			} else if n, is := isInt(u.Field(i).Type()); is && n.Kind() != types.Int {
				v = t.typ(u.Field(i).Type()) + "(" + v + ")"
			}
			s = append(s, v)
		}
		return t.typ(ty) + "{" + strings.Join(s, ", ") + "}"
	case *types.Array, *types.Slice:
		var elem types.Type
		n := int64(0)
		if a, ok := u.(*types.Array); ok {
			elem, n = a.Elem(), a.Len()
		} else {
			elem = u.(*types.Slice).Elem()
		}
		items := map[int64]string{}
		at, most := int64(0), int64(0)
		for _, e := range x.Elts {
			if t.dropped(e) {
				continue
			}
			if kv, ok := e.(*ast.KeyValueExpr); ok {
				at, _ = constant.Int64Val(t.info.Types[kv.Key].Value)
				e = kv.Value
			}
			items[at] = item(e)
			at++
			most = max(most, at)
		}
		var s []string
		for i := int64(0); i < most; i++ {
			v, ok := items[i]
			if !ok {
				v = "{}"
			} else if b, is := isInt(elem); is && b.Kind() != types.Int {
				v = t.typ(elem) + "(" + v + ")"
			}
			s = append(s, v)
		}
		if _, ok := u.(*types.Array); ok {
			if len(s) == 0 {
				return t.typ(ty) + "{}"
			}
			return fmt.Sprintf("Array<%s, %d>{{%s}}", t.typ(elem), n, strings.Join(s, ", "))
		}
		if escapes(elem) {
			return t.typ(ty) + "{" + strings.Join(s, ", ") + "}"
		}
		return "go::list<" + t.typ(elem) + ">({" + strings.Join(s, ", ") + "})"
	}
	if m, ok := u.(*types.Map); ok {
		var s []string
		for _, e := range x.Elts {
			kv := e.(*ast.KeyValueExpr)
			v := item(kv.Value)
			if isPointer(m.Elem()) {
				v = "new " + strings.Replace(v, "*{", "{", 1)
			}
			s = append(s, "{"+t.expr(kv.Key)+", "+v+"}")
		}
		return t.typ(ty) + "{" + strings.Join(s, ", ") + "}"
	}
	return t.fail(x, "literal of %s", ty)
}

// dropped tells whether e is a record with a Name that -drop has.
func (t *tr) dropped(e ast.Expr) bool {
	c, ok := e.(*ast.CompositeLit)
	if !ok {
		return false
	}
	for _, x := range c.Elts {
		if kv, ok := x.(*ast.KeyValueExpr); ok {
			if k, ok := kv.Key.(*ast.Ident); ok && k.Name == "Name" {
				if v := t.info.Types[kv.Value].Value; v != nil && t.drop[constant.StringVal(v)] {
					return true
				}
			}
		}
	}
	return false
}

// escapes tells whether a function gives away closures: these must hold
// copies, for its own variables end with it.
func escapes(x types.Type) bool {
	switch x := x.Underlying().(type) {
	case *types.Signature:
		return true
	case *types.Slice:
		return escapes(x.Elem())
	case *types.Struct:
		for i := 0; i < x.NumFields(); i++ {
			if _, ok := x.Field(i).Type().Underlying().(*types.Signature); ok {
				return true
			}
		}
	}
	return false
}

// ---- statements

func (t *tr) block(b *ast.BlockStmt) {
	for _, s := range b.List {
		t.stmt(s)
	}
}

func (t *tr) nested(b *ast.BlockStmt) {
	t.indent++
	t.block(b)
	t.indent--
}

// mentions tells whether e uses another variable that is called n.
func (t *tr) mentions(e ast.Expr, n string) bool {
	found := false
	ast.Inspect(e, func(x ast.Node) bool {
		if s, ok := x.(*ast.SelectorExpr); ok {
			ast.Inspect(s.X, func(y ast.Node) bool {
				if i, ok := y.(*ast.Ident); ok && i.Name == n {
					found = true
				}
				return true
			})
			return false
		}
		if i, ok := x.(*ast.Ident); ok && i.Name == n {
			found = true
		}
		return true
	})
	return found
}

func (t *tr) assign(s *ast.AssignStmt) {
	blank := func(e ast.Expr) bool { i, ok := e.(*ast.Ident); return ok && i.Name == "_" }
	fresh := func(e ast.Expr) bool {
		i, ok := e.(*ast.Ident)
		return ok && s.Tok == token.DEFINE && t.info.Defs[i] != nil
	}
	store := func(l ast.Expr, v string) {
		switch {
		case blank(l):
		case fresh(l):
			o := t.info.Defs[l.(*ast.Ident)]
			t.line("%s %s = %s;", t.typ(o.Type()), name(o.Name()), v)
		default:
			t.line("%s = %s;", t.expr(l), v)
		}
	}
	if len(s.Lhs) > 1 && len(s.Rhs) == 1 {
		v := t.temp("r")
		value := t.expr(s.Rhs[0])
		if x, ok := s.Rhs[0].(*ast.IndexExpr); ok { // of a map
			value = "go::lookup(" + t.expr(x.X) + ", " + t.expr(x.Index) + ")"
		}
		t.line("const auto %s = %s;", v, value)
		for i, l := range s.Lhs {
			store(l, fmt.Sprintf("std::get<%d>(%s)", i, v))
		}
		return
	}
	if s.Tok != token.DEFINE && s.Tok != token.ASSIGN {
		l, r := s.Lhs[0], s.Rhs[0]
		op := strings.TrimSuffix(s.Tok.String(), "=")
		if t.calls(l) {
			fmt.Fprintf(os.Stderr, "%s: ORDER of an assignment\n", t.at(s))
		}
		switch {
		case (op == "<<" || op == ">>") && t.info.Types[r].Value == nil:
			t.line("%s = %s<%s>(%s, %s);", t.expr(l), map[string]string{"<<": "go::shl", ">>": "go::shr"}[op], t.typ(t.typeOf(l)), t.expr(l), t.expr(r))
		case op == "&^":
			t.line("%s &= ~%s;", t.expr(l), t.paren(r))
		default:
			t.line("%s %s= %s;", t.expr(l), op, t.expr(r))
		}
		return
	}
	if len(s.Lhs) == 1 {
		l, r := s.Lhs[0], s.Rhs[0]
		if !fresh(l) && t.calls(l) {
			fmt.Fprintf(os.Stderr, "%s: ORDER of an assignment\n", t.at(s))
		}
		if blank(l) {
			t.line("(void)(%s);", t.expr(r))
			return
		}
		if fresh(l) {
			o := t.info.Defs[l.(*ast.Ident)]
			if _, ok := r.(*ast.FuncLit); ok {
				t.line("const auto %s = %s;", name(o.Name()), t.expr(r))
				return
			}
			if t.mentions(r, o.Name()) {
				v := t.temp("v")
				t.line("const auto %s = %s;", v, t.expr(r))
				store(l, v)
				return
			}
		}
		if i, ok := r.(*ast.Ident); ok && i.Name == "nil" {
			store(l, t.typ(t.typeOf(l))+"{}")
			return
		}
		store(l, t.expr(r))
		return
	}
	// a, b = b, a: all the right sides first, unless nothing meets
	simple := true
	for i := range s.Lhs {
		if !fresh(s.Lhs[i]) {
			simple = false
		} else {
			for j := range s.Rhs {
				if j >= i && t.mentions(s.Rhs[j], s.Lhs[i].(*ast.Ident).Name) {
					simple = false
				}
			}
		}
	}
	if simple {
		for i := range s.Lhs {
			store(s.Lhs[i], t.expr(s.Rhs[i]))
		}
		return
	}
	var v []string
	for i := range s.Rhs {
		if blank(s.Lhs[i]) {
			v = append(v, "")
			continue
		}
		n := t.temp("v")
		v = append(v, n)
		ty := t.typeOf(s.Lhs[i])
		if ty == nil {
			ty = t.info.Defs[s.Lhs[i].(*ast.Ident)].Type()
		}
		r := t.expr(s.Rhs[i])
		if id, ok := s.Rhs[i].(*ast.Ident); ok && id.Name == "nil" {
			r = t.typ(ty) + "{}"
		}
		t.line("const %s %s = %s;", t.typ(ty), n, r)
	}
	for i := range s.Lhs {
		store(s.Lhs[i], v[i])
	}
}

func (t *tr) decl(d *ast.GenDecl) {
	for _, sp := range d.Specs {
		v, ok := sp.(*ast.ValueSpec)
		if !ok {
			t.fail(d, "local type")
			continue
		}
		for i, n := range v.Names {
			o := t.info.Defs[n]
			if n.Name == "_" {
				continue
			}
			if c, ok := o.(*types.Const); ok {
				var e ast.Expr
				if i < len(v.Values) {
					e = v.Values[i]
				}
				t.line("%s", t.constant(c, e))
				continue
			}
			switch {
			case i < len(v.Values):
				t.line("%s %s = %s;", t.typ(o.Type()), name(n.Name), t.expr(v.Values[i]))
			default:
				t.line("%s %s{};", t.typ(o.Type()), name(n.Name))
			}
		}
	}
}

func (t *tr) constant(c *types.Const, e ast.Expr) string {
	ty := t.typ(c.Type())
	if c.Val().Kind() == constant.String {
		return fmt.Sprintf("static const Slice<uint8_t> %s = text(%s);", name(c.Name()), quote(constant.StringVal(c.Val())))
	}
	if c.Val().Kind() == constant.Bool {
		return fmt.Sprintf("constexpr bool %s = %v;", name(c.Name()), constant.BoolVal(c.Val()))
	}
	v := number(c.Val())
	if strings.HasSuffix(v, "u") && ty == "int" {
		ty = "uint32_t"
	}
	if e != nil && t.plain(e) {
		iota := false
		ast.Inspect(e, func(n ast.Node) bool {
			if i, ok := n.(*ast.Ident); ok {
				o := t.info.Uses[i]
				if i.Name == "iota" || o != nil && o.Parent() == t.pkg.Scope() && !t.written[o] {
					iota = true // or one that comes later
				}
			}
			return true
		})
		if !iota {
			v = t.expr(e)
		}
	}
	t.written[c] = true
	return fmt.Sprintf("constexpr %s %s = %s;", ty, name(c.Name()), v)
}

func (t *tr) scoped(init ast.Stmt, f func()) {
	if init == nil {
		f()
		return
	}
	t.line("{")
	t.indent++
	t.stmt(init)
	f()
	t.indent--
	t.line("}")
}

func (t *tr) ifStmt(s *ast.IfStmt) {
	t.scoped(s.Init, func() {
		t.line("if (%s) {", t.expr(s.Cond))
		t.nested(s.Body)
		t.elseOf(s.Else)
	})
}

func (t *tr) elseOf(e ast.Stmt) {
	switch e := e.(type) {
	case nil:
		t.line("}")
	case *ast.BlockStmt:
		t.line("} else {")
		t.nested(e)
		t.line("}")
	case *ast.IfStmt:
		if e.Init == nil {
			t.line("} else if (%s) {", t.expr(e.Cond))
			t.nested(e.Body)
			t.elseOf(e.Else)
			return
		}
		t.line("} else {")
		t.indent++
		t.ifStmt(e)
		t.indent--
		t.line("}")
	}
}

func (t *tr) loop(f func()) {
	t.breaks = append(t.breaks, "")
	f()
	t.breaks = t.breaks[:len(t.breaks)-1]
}

func (t *tr) forStmt(s *ast.ForStmt) {
	t.scoped(s.Init, func() {
		cond, post := "", ""
		if s.Cond != nil {
			cond = " " + t.expr(s.Cond)
		}
		if s.Post != nil {
			keep, in := t.out, t.indent
			t.out, t.indent = &bytes.Buffer{}, 0
			t.stmt(s.Post)
			post = strings.TrimSpace(t.out.String())
			t.out, t.indent = keep, in
			if strings.Count(post, ";") == 1 {
				post = " " + strings.TrimSuffix(post, ";")
			} else {
				post = " [&] { " + strings.ReplaceAll(post, "\n", " ") + " }()"
			}
		}
		if s.Cond != nil && s.Post == nil {
			t.line("while (%s) {", strings.TrimSpace(cond))
		} else {
			t.line("for (;%s;%s) {", cond, post)
		}
		t.loop(func() { t.nested(s.Body) })
		t.line("}")
	})
}

func (t *tr) rangeStmt(s *ast.RangeStmt) {
	id := func(e ast.Expr) string {
		if e == nil {
			return ""
		}
		if i := e.(*ast.Ident); i.Name != "_" {
			return name(i.Name)
		}
		return ""
	}
	if s.Tok == token.ASSIGN {
		t.fail(s, "range with =")
	}
	k, v := id(s.Key), id(s.Value)
	ty := t.typeOf(s.X)
	if b, ok := isInt(ty); ok {
		c := t.typ(ty)
		if b.Info()&types.IsUntyped != 0 {
			c = "int"
		}
		if s.Key != nil && t.info.Defs[s.Key.(*ast.Ident)] != nil {
			c = t.typ(t.info.Defs[s.Key.(*ast.Ident)].Type())
		}
		if k == "" {
			k = t.temp("i")
		}
		end := t.expr(s.X)
		if t.info.Types[s.X].Value == nil {
			n := t.temp("n")
			t.line("for (%s %s = 0, %s = %s; %s < %s; %s++) {", c, k, n, end, k, n, k)
		} else {
			t.line("for (%s %s = 0; %s < %s; %s++) {", c, k, k, end, k)
		}
		t.loop(func() { t.nested(s.Body) })
		t.line("}")
		return
	}
	var elem types.Type
	switch u := ty.Underlying().(type) {
	case *types.Slice:
		elem = u.Elem()
	case *types.Array:
		elem = u.Elem()
	case *types.Basic:
		elem = types.Typ[types.Uint8]
	default:
		t.fail(s, "range over %s", ty)
		return
	}
	over := t.temp("s")
	if v != "" && k == "" {
		t.line("for (const auto& %s : %s) {", v+"_", t.expr(s.X))
		t.indent++
		t.line("%s %s = %s;", t.typ(elem), v, v+"_")
		t.loop(func() { t.block(s.Body) })
		t.indent--
		t.line("}")
		return
	}
	if k == "" {
		k = t.temp("i")
	}
	t.line("{")
	t.indent++
	t.line("const auto& %s = %s;", over, t.expr(s.X))
	count := t.temp("n")
	t.line("for (int %s = 0, %s = go::len(%s); %s < %s; %s++) {", count+"i", count, over, count+"i", count, count+"i")
	t.indent++
	t.line("int %s = %s;", k, count+"i")
	t.line("(void)%s;", k)
	if v != "" {
		t.line("%s %s = %s[%s];", t.typ(elem), v, over, k)
	}
	t.loop(func() { t.block(s.Body) })
	t.indent--
	t.line("}")
	t.indent--
	t.line("}")
}

func (t *tr) leavesSwitch(s *ast.SwitchStmt) bool {
	found := false
	var walk func(n ast.Node) bool
	walk = func(n ast.Node) bool {
		switch x := n.(type) {
		case *ast.ForStmt, *ast.RangeStmt, *ast.SwitchStmt, *ast.FuncLit:
			return n == ast.Node(s)
		case *ast.BranchStmt:
			if x.Tok == token.BREAK && x.Label == nil {
				found = true
			}
		}
		return true
	}
	ast.Inspect(s, walk)
	return found
}

func (t *tr) switchStmt(s *ast.SwitchStmt) {
	t.scoped(s.Init, func() {
		tag := ""
		if s.Tag != nil {
			tag = t.temp("on")
			t.line("const %s %s = %s;", t.typ(types.Default(t.typeOf(s.Tag))), tag, t.expr(s.Tag))
		}
		end := ""
		if t.leavesSwitch(s) {
			end = t.temp("end")
		}
		var other *ast.CaseClause
		first := true
		t.breaks = append(t.breaks, end)
		for _, c := range s.Body.List {
			c := c.(*ast.CaseClause)
			if c.List == nil {
				other = c
				continue
			}
			var tests []string
			for _, e := range c.List {
				if tag != "" {
					tests = append(tests, tag+" == "+t.paren(e))
				} else if len(c.List) > 1 {
					tests = append(tests, t.paren(e))
				} else {
					tests = append(tests, t.expr(e))
				}
			}
			start := "} else if"
			if first {
				start = "if"
			}
			first = false
			t.line("%s (%s) {", start, strings.Join(tests, " || "))
			t.nested(&ast.BlockStmt{List: c.Body})
		}
		if other != nil {
			if first {
				t.line("{")
			} else {
				t.line("} else {")
			}
			t.nested(&ast.BlockStmt{List: other.Body})
		}
		t.line("}")
		t.breaks = t.breaks[:len(t.breaks)-1]
		if end != "" {
			t.line("%s:;", end)
		}
	})
}

func (t *tr) stmt(s ast.Stmt) {
	switch s := s.(type) {
	case *ast.AssignStmt:
		t.assign(s)
	case *ast.ExprStmt:
		t.line("%s;", t.expr(s.X))
	case *ast.IncDecStmt:
		t.line("%s%s;", t.paren(s.X), s.Tok)
	case *ast.ReturnStmt:
		switch {
		case len(s.Results) == 0 && t.named:
			var r []string
			for i := 0; i < t.results.Len(); i++ {
				r = append(r, name(t.results.At(i).Name()))
			}
			if len(r) == 1 {
				t.line("return %s;", r[0])
			} else {
				t.line("return {%s};", strings.Join(r, ", "))
			}
		case len(s.Results) == 0:
			t.line("return;")
		case len(s.Results) == 1:
			if i, ok := s.Results[0].(*ast.Ident); ok && i.Name == "nil" {
				t.line("return {};")
				return
			}
			t.line("return %s;", t.expr(s.Results[0]))
		default:
			t.order(s, s.Results...)
			var r []string
			for i, e := range s.Results {
				r = append(r, t.typ(t.results.At(i).Type())+"("+t.expr(e)+")")
			}
			t.line("return {%s};", strings.Join(r, ", "))
		}
	case *ast.BlockStmt:
		t.line("{")
		t.nested(s)
		t.line("}")
	case *ast.IfStmt:
		t.ifStmt(s)
	case *ast.ForStmt:
		t.forStmt(s)
	case *ast.RangeStmt:
		t.rangeStmt(s)
	case *ast.SwitchStmt:
		t.switchStmt(s)
	case *ast.DeclStmt:
		t.decl(s.Decl.(*ast.GenDecl))
	case *ast.DeferStmt:
		c := s.Call
		if f, ok := c.Fun.(*ast.FuncLit); ok {
			t.line("const Defer %s{%s};", t.temp("later"), t.expr(f))
			return
		}
		var a []string // the arguments are those of now
		for _, e := range c.Args {
			v := t.temp("v")
			t.line("const auto %s = %s;", v, t.expr(e))
			a = append(a, v)
		}
		t.used["call"+t.at(c.Fun)+fmt.Sprint(c.Fun.Pos())] = true
		t.line("const Defer %s{[&] { %s(%s); }};", t.temp("later"), t.expr(c.Fun), strings.Join(a, ", "))
	case *ast.LabeledStmt:
		t.stmt(s.Stmt)
		t.line("%s_end:;", s.Label.Name)
	case *ast.BranchStmt:
		switch {
		case s.Tok == token.BREAK && s.Label != nil:
			t.line("goto %s_end;", s.Label.Name)
		case s.Tok == token.BREAK:
			if l := t.breaks[len(t.breaks)-1]; l != "" {
				t.line("goto %s;", l)
			} else {
				t.line("break;")
			}
		case s.Tok == token.CONTINUE && s.Label == nil:
			t.line("continue;")
		default:
			t.fail(s, "%s %v", s.Tok, s.Label)
		}
	case *ast.EmptyStmt:
	default:
		t.fail(s, "%T", s)
	}
}

// ---- declarations

func comment(g *ast.CommentGroup, indent string) string {
	if g == nil {
		return ""
	}
	var b strings.Builder
	for _, c := range g.List {
		b.WriteString(indent + strings.TrimSpace(c.Text) + "\n")
	}
	return b.String()
}

func (t *tr) head(f *types.Func, class string) string {
	sig := f.Type().(*types.Signature)
	n := name(f.Name())
	if class != "" {
		n = class + "::" + n
	}
	return t.result(sig.Results()) + " " + n + "(" + t.params(sig.Params()) + ")"
}

func main() {
	dir := flag.String("dir", "", "")
	ns := flag.String("ns", "", "")
	out := flag.String("out", "", "")
	header := flag.String("name", "", "")
	files := flag.String("files", "", "")
	skip := flag.String("skip", "", "")
	pure := flag.String("pure", "", "")
	include := flag.String("include", "", "the headers written by hand")
	source := flag.String("source", "", "for the head of each file")
	drop := flag.String("drop", "", "records in lists to leave out, by their Name")
	change := flag.String("set", "", "other values for constants: name=number,...")
	extra := flag.String("extra", "", "a file with more declarations for a type: Type:file")
	flag.Parse()

	fset := token.NewFileSet()
	pkgs, err := parser.ParseDir(fset, *dir, func(i os.FileInfo) bool { return !strings.HasSuffix(i.Name(), "_test.go") }, parser.ParseComments)
	if err != nil {
		panic(err)
	}
	want := newSet(*files)
	for _, p := range pkgs {
		var all []*ast.File
		var names []string
		for n := range p.Files {
			names = append(names, n)
		}
		sort.Strings(names)
		for _, n := range names {
			all = append(all, p.Files[n])
		}
		for _, c := range strings.Split(*change, ",") {
			if n, v, ok := strings.Cut(c, "="); ok {
				setConstant(all, n, v)
			}
		}
		info := &types.Info{Types: map[ast.Expr]types.TypeAndValue{}, Uses: map[*ast.Ident]types.Object{},
			Defs: map[*ast.Ident]types.Object{}, Selections: map[*ast.SelectorExpr]*types.Selection{}}
		conf := types.Config{Importer: importer.ForCompiler(fset, "source", nil)}
		pkg, err := conf.Check(p.Name, fset, all, info)
		if err != nil {
			panic(err)
		}
		t := &tr{fset: fset, info: info, pkg: pkg, skip: newSet(*skip), pure: newSet(*pure), used: set{}, members: set{}, records: set{}, drop: newSet(*drop), written: map[types.Object]bool{}}

		for _, o := range info.Defs {
			switch o := o.(type) {
			case *types.Func:
				if o.Type().(*types.Signature).Recv() != nil {
					t.members[o.Name()] = true
				}
			case *types.Var:
				if o.IsField() {
					t.members[o.Name()] = true
				}
			}
		}
		var aliases, consts, structs, protos, vars bytes.Buffer
		methods := map[string]*bytes.Buffer{}
		var order []string
		bodies := map[string]*bytes.Buffer{}
		type kept struct {
			name string
			spec *ast.TypeSpec
			doc  string
		}
		var kinds []kept
		for i, f := range all {
			base := strings.TrimSuffix(filepath.Base(names[i]), ".go")
			selected := want[base]
			if !selected && !want[base+":const"] {
				continue
			}
			body := &bytes.Buffer{}
			for _, d := range f.Decls {
				switch d := d.(type) {
				case *ast.GenDecl:
					for _, sp := range d.Specs {
						switch sp := sp.(type) {
						case *ast.ValueSpec:
							doc := comment(d.Doc, "")
							if len(d.Specs) > 1 && sp != d.Specs[0] {
								doc = ""
							}
							if d.Tok == token.CONST {
								consts.WriteString(doc + comment(sp.Doc, ""))
							}
							for j, n := range sp.Names {
								if n.Name == "_" || t.skip[n.Name] {
									continue
								}
								var e ast.Expr
								if j < len(sp.Values) {
									e = sp.Values[j]
								}
								if c, ok := info.Defs[n].(*types.Const); ok {
									if iotaOf(d) {
										e = nil
									}
									tail := ""
									if sp.Comment != nil && j == len(sp.Names)-1 {
										tail = "  " + strings.TrimSpace(sp.Comment.List[0].Text)
									}
									fmt.Fprintf(&consts, "%s%s\n", t.constant(c, e), tail)
								} else if d.Tok == token.VAR && selected {
									o := info.Defs[n]
									ty := t.typ(o.Type())
									fmt.Fprintf(&vars, "extern %s %s;\n", ty, name(n.Name))
									init := "{}"
									t.capture = ""
									if e != nil {
										init = " = " + t.expr(e)
									}
									fmt.Fprintf(body, "%s%s %s%s;\n\n", doc, ty, name(n.Name), init)
								}
							}
						case *ast.TypeSpec:
							if !t.skip["type "+sp.Name.Name] && selected {
								kinds = append(kinds, kept{sp.Name.Name, sp, comment(d.Doc, "")})
							}
						}
					}
					consts.WriteString("\n")
				case *ast.FuncDecl:
					if !selected {
						continue
					}
					o := info.Defs[d.Name].(*types.Func)
					sig := o.Type().(*types.Signature)
					class, full, pointer := "", d.Name.Name, false
					if r := sig.Recv(); r != nil {
						rt := r.Type()
						if p, ok := rt.(*types.Pointer); ok {
							rt, pointer = p.Elem(), true
						}
						class = typeName(rt.(*types.Named).Obj().Name())
						full = class + "." + full
					}
					if t.skip[full] || t.skip[d.Name.Name] {
						continue
					}
					if class == "" {
						fmt.Fprintf(&protos, "%s;\n", t.head(o, ""))
					} else {
						if methods[class] == nil {
							methods[class] = &bytes.Buffer{}
						}
						fmt.Fprintf(methods[class], "    %s;\n", t.head(o, ""))
					}
					t.out, t.indent, t.temps, t.breaks = body, 0, 0, nil
					t.results = sig.Results()
					t.capture = "&"
					for i := 0; i < sig.Results().Len(); i++ {
						if escapes(sig.Results().At(i).Type()) {
							t.capture = "="
						}
					}
					t.named = sig.Results().Len() > 0 && sig.Results().At(0).Name() != ""
					body.WriteString(comment(d.Doc, ""))
					t.line("%s {", t.head(o, class))
					t.indent++
					if class != "" && len(d.Recv.List[0].Names) > 0 {
						r := name(d.Recv.List[0].Names[0].Name)
						uses := false
						ast.Inspect(d.Body, func(n ast.Node) bool {
							if i, ok := n.(*ast.Ident); ok && info.Uses[i] == types.Object(sig.Recv()) {
								uses = true
							}
							return true
						})
						if uses && pointer {
							t.line("%s* const %s = this;", class, r)
						} else if uses {
							t.line("%s %s = *this;", class, r)
						}
					}
					if t.named {
						for i := 0; i < sig.Results().Len(); i++ {
							r := sig.Results().At(i)
							t.line("%s %s{};", t.typ(r.Type()), name(r.Name()))
						}
					}
					t.block(d.Body)
					t.indent--
					t.line("}\n")
				}
			}
			if selected {
				order = append(order, base)
				bodies[base] = body
			}
		}
		// The types in the order that they need each other: those that others
		// hold by value first.
		done := set{}
		var emit func(k kept)
		emit = func(k kept) {
			if done[k.name] {
				return
			}
			done[k.name] = true
			o := pkg.Scope().Lookup(k.name).Type()
			st, ok := o.Underlying().(*types.Struct)
			if !ok {
				if _, isMethods := o.Underlying().(*types.Interface); !isMethods {
					fmt.Fprintf(&aliases, "%susing %s = %s;\n\n", k.doc, typeName(k.name), t.typ(o.Underlying()))
				}
				return
			}
			for i := 0; i < st.NumFields(); i++ {
				ft := st.Field(i).Type()
				for {
					if a, ok := ft.(*types.Array); ok {
						ft = a.Elem()
						continue
					}
					if a, ok := ft.(*types.Slice); ok {
						ft = a.Elem()
						continue
					}
					break
				}
				if n, ok := ft.(*types.Named); ok {
					for _, other := range kinds {
						if other.name == n.Obj().Name() {
							emit(other)
						}
					}
				}
			}
			class := typeName(k.name)
			fmt.Fprintf(&structs, "%sstruct %s {\n", k.doc, class)
			for i := 0; i < st.NumFields(); i++ {
				f := st.Field(i)
				if t.skip[class+"."+f.Name()] {
					continue
				}
				fmt.Fprintf(&structs, "    %s %s;\n", t.typ(f.Type()), field(f))
			}
			if m := methods[class]; m != nil {
				fmt.Fprintf(&structs, "\n%s", m.String())
			}
			if types.Comparable(o) && !strings.Contains(*extra, class+":") {
				fmt.Fprintf(&structs, "    bool operator==(const %s&) const = default;\n", class)
			}
			if parts := strings.SplitN(*extra, ":", 2); len(parts) == 2 && parts[0] == class {
				fmt.Fprintf(&structs, "\n#include \"%s\"\n", parts[1])
			}
			structs.WriteString("};\n\n")
		}
		var forward bytes.Buffer
		for _, k := range kinds {
			if _, ok := pkg.Scope().Lookup(k.name).Type().Underlying().(*types.Struct); ok {
				fmt.Fprintf(&forward, "struct %s;\n", typeName(k.name))
			}
		}
		for _, k := range kinds {
			emit(k)
		}
		top := "// SPDX-FileCopyrightText: 2026 voobrazimoe\n// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer\n// SPDX-License-Identifier: MIT\n//\n// Made by tools/go2cpp from " + *source + ". Do not change it here.\n\n"
		var h bytes.Buffer
		h.WriteString(top + "#pragma once\n\n")
		for _, i := range strings.Split(*include, ",") {
			fmt.Fprintf(&h, "#include \"%s\"\n", i)
		}
		fmt.Fprintf(&h, "\nnamespace %s {\n\n%s\n%s\n%s%s\n%s\n}  // namespace %s\n", *ns, forward.String()+"\n"+aliases.String()+t.recordText, consts.String(), structs.String(), protos.String(), vars.String(), *ns)
		write(filepath.Join(*out, *header+".h"), h.Bytes())
		for _, b := range order {
			var c bytes.Buffer
			fmt.Fprintf(&c, "%s#include \"%s.h\"\n\nnamespace %s {\n\n%s}  // namespace %s\n", top, *header, *ns, bodies[b].String(), *ns)
			write(filepath.Join(*out, *header+"_"+b+".cpp"), c.Bytes())
		}
	}
}

func setConstant(files []*ast.File, name, value string) {
	found := false
	for _, f := range files {
		ast.Inspect(f, func(n ast.Node) bool {
			if s, ok := n.(*ast.ValueSpec); ok && len(s.Names) == 1 && s.Names[0].Name == name && len(s.Values) == 1 {
				s.Values[0] = &ast.BasicLit{ValuePos: s.Values[0].Pos(), Kind: token.INT, Value: value}
				found = true
			}
			return true
		})
	}
	if !found {
		panic("no constant " + name)
	}
}

func iotaOf(d *ast.GenDecl) bool {
	found := false
	ast.Inspect(d, func(n ast.Node) bool {
		if i, ok := n.(*ast.Ident); ok && i.Name == "iota" {
			found = true
		}
		return true
	})
	return found
}

func write(path string, b []byte) {
	b = append(bytes.TrimRight(b, "\n"), '\n')
	if err := os.WriteFile(path, b, 0o644); err != nil {
		panic(err)
	}
}
