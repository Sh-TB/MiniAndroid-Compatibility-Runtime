package com.probe.hlaw2;

/** Two call sites with DIFFERENT STATIC TYPES for the same inherited call.
 *  javac emits the method-ref class from the STATIC TYPE:
 *    hashConcrete → invoke-virtual Lcom/probe/hlaw2/Key;.hashCode
 *    hashObject   → invoke-virtual Ljava/lang/Object;.hashCode
 *  The runtime must answer ONE value for both spellings (F-M39-906 wave 2). */
public class Holder {
    static int hashConcrete(Key k) { return k.hashCode(); }
    static int hashObject(Object o) { return o.hashCode(); }
}
