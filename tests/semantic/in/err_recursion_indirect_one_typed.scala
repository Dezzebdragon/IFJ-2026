import ifj26.*

def a(n: Int): Int =
  b(n)

def b(n: Int) =
  a(n)

@main
def main(): Unit =
  val r = a(1)
