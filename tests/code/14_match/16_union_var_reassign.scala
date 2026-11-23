import ifj26.*

@main def main(): Unit =
  var v: Int | String = 5
  v = "hello"
  val r = v match
    case n: Int => "int"
    case s: String => s
    case _ => "?"
  print(r)
  print("\n")
