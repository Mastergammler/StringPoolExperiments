---
created: 2026-12-01T11:55
finished: 
---
#ticket/open

## Tasks
- [ ] What approach to actually take?
- [x] String replace-copy function 
- [x] Special case, string actual replace


## Description

```c
// Copies the strings and replaces the internal 
// sections with the new str content
// allows insert because of that
str str_repl(StrPoolOpt,str,char,str);
str str_repl_n(StrPoolOpt,str,char,str,int);

// overrides the actual memory
// only works for non static & non-slice
// because it changes the string in place, you can also only 
// do char-by-char replace
ErrResult str_override_ch(str,char,char);
ErrResult str_override_ch_n(str,char,char,int);
```

**How to actually handle replace?**
- Problem is, usually strings are readonly when written
    -> Especially cstrings and silces should NOT be able to modify the source
    -> Also the problem, if you have the source and modify it, then any 
       substring will change also
    => Does it even make sense, to have a actual replace function?
- Would it be better to have a copy function instead?
    -> A copy replace?

> There might be places, where you would want to actually replace certain 
> strings in the original buffer, but this should not be the default
> Because it get's very hard to track which string was modified by who etc
> And in alot of cases, you might just want to print something out, and not 
> replace the source string
>
> -> I might need a special set of function, for a actual replace source
>    and the default case, should probably just be a copy replace?
> => A copy replace, would then *also be able, to insert*!


