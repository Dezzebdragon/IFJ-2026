import ifj26.*

def greet(n: String): String = "hi " + n

@main def main(): Unit =
  val r = greet("bob")
  print(r)
  print("\n")
