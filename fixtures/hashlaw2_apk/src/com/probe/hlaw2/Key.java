package com.probe.hlaw2;

/** A key class that does NOT override hashCode/equals — like the Compose
 *  provider-map keys (notepad's LN/g1; / LN/C;) whose inherited
 *  Object.hashCode is answered by the runtime at the framework boundary. */
public class Key {
    public final String name;
    public Key(String name) { this.name = name; }
}
