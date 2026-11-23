import ifj26.*

case class Person(name: String, age: Int)

@main def main(): Unit =
  val p = Person("ann", 30)
  val n = p.name
  val a = p.age
  print(n)
  print(" ")
  print(a)
  print("\n")
