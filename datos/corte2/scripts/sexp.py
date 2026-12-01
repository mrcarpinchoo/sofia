import re
def tokenize(s):
    i=0;n=len(s);out=[]
    while i<n:
        c=s[i]
        if c in ' \t\r\n': i+=1
        elif c=='(' or c==')': out.append(c); i+=1
        elif c=='"':
            j=i+1;buf=[]
            while j<n and s[j]!='"':
                if s[j]=='\\' and j+1<n: buf.append(s[j+1]); j+=2
                else: buf.append(s[j]); j+=1
            out.append(('S',''.join(buf))); i=j+1
        else:
            j=i
            while j<n and s[j] not in ' \t\r\n()': j+=1
            out.append(s[i:j]); i=j
    return out
def parse(s):
    t=tokenize(s);pos=0
    def rd():
        nonlocal pos
        if t[pos]=='(':
            pos+=1;l=[]
            while t[pos]!=')': l.append(rd())
            pos+=1;return l
        x=t[pos];pos+=1
        return x[1] if isinstance(x,tuple) else x
    return rd()
def find(node,name):
    return [c for c in node if isinstance(c,list) and c and c[0]==name]
def prop(node,key):
    for c in node:
        if isinstance(c,list) and c and c[0]=='property' and c[1]==key: return c[2]
